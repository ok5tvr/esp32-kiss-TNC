#include "tx.h"
#include "motion.h"
#include "usb/usb_host.h"
#include "usb/cdc_acm_host.h"
#include "esp_ota_ops.h"
#include "esp_app_desc.h"
static QueueHandle_t outgoing;
static atomic_uint txok,txfail;
static atomic_bool updating;
typedef struct {char call[10];unsigned direct,net;double lat,lon;bool mapped,last_direct;char sym[3];unsigned packets,last,fix;Motion motion;} Station;
static Station stations[32];
static unsigned index_next;
static char messages[16][128];
static unsigned mi;
static Station *station(const char *s,bool create){
    for(int i=0;i<32;i++)if(!strcmp(stations[i].call,s))return stations+i;
    if(!create)return NULL;
    Station *v=&stations[index_next++%32];*v=(Station){0};strcpy(v->call,s);return v;
}
static bool recent(unsigned stamp){return stamp&&now()+1-stamp<1800;}
static bool submit(Tx *t,const char *label){
    if(!cfg.tx||usb_state!=1||updating)return false;
    snprintf(t->label,sizeof t->label,"%s",label);t->at=now();
    if(xQueueSend(outgoing,t,0))return true;
    txfail++;return false;
}
static atomic_uint digi_tx,digi_dup;
static void digi_receive(const uint8_t *p,size_t n){
    static DigiCache cache;
    if(!cfg.tx||!(cfg.w1||cfg.w2||cfg.wide||cfg.direct))return;
    DigiPolicy policy={cfg.w1,cfg.wide,cfg.w2,cfg.direct};
    Tx t;unsigned key;
    if(!digi_build(&t,p,n,cfg.call,policy,&key))return;
    unsigned ts=now();
    if(digi_seen(&cache,key,ts)){digi_dup++;return;}
    if(submit(&t,"DIGI"))digi_mark(&cache,key,ts);
}
static bool send_info(const char *s,const char *label){
    Tx t;
    return originate(&t,cfg.call,s)&&submit(&t,label);
}
static bool beacon(void){
    if(!cfg.loc)return false;
    char s[140];
    beacon_info(s,sizeof s,cfg.lat,cfg.lon,cfg.sym,cfg.comment);
    return send_info(s,"Beacon");
}
void pump_tx(cdc_acm_dev_hdl_t dev){
    static unsigned next,period;
    if(updating)return;
    if(cfg.tx&&cfg.auto_bc&&now()>=period){
        if(!period)period=now()+30;
        else if(beacon())period=now()+cfg.minutes*60;
    }
    if(now()<next)return;
    Tx t;
    if(!xQueueReceive(outgoing,&t,0))return;
    if(now()-t.at>15){txfail++;return;}
    next=now()+4;
    esp_err_t e=cdc_acm_host_data_tx_blocking(dev,t.data,t.len,1500);
    if(e==ESP_OK){if(!strcmp(t.label,"DIGI"))digi_tx++;txok++;record("USB TX",t.label);}
    else{txfail++;record("USB ERROR",esp_err_to_name(e));}
}
void purge_tx(void){xQueueReset(outgoing);}
static bool target(const char *info,char *dest){
    if(strlen(info)<12||info[0]!=':'||info[10]!=':')return false;
    memcpy(dest,info+1,9);dest[9]=0;
    for(int i=8;i>=0&&dest[i]==' ';i--)dest[i]=0;
    return address(dest);
}
static void remember(const char *channel,const char *sender,const char *info){
    char *m=messages[mi++%16];
    snprintf(m,128,"%s %s %.90s",channel,sender,info);
    for(;*m;m++)if(*m<32||*m>126)*m='.';
}
static bool from_rf(Frame *f,const uint8_t *p,size_t n){
    char src[10]={0},dest[10];
    const char *gt=strchr(f->line,'>');
    memcpy(src,f->line,gt-f->line);
    if(!strcmp(src,cfg.call))return false;
    char *info=strchr(f->line,':')+1;
    if(cfg.down&&cfg.tx)strstr(f->line,",qAO,")[3]='R';
    bool direct=true;
    for(unsigned i=14;!(p[i]&1);i+=7)if(p[i+7]&128)direct=false;
    xSemaphoreTake(lock,portMAX_DELAY);
    Station *v=station(src,true);
    if(direct)v->direct=now()+1;
    v->last=now();v->last_direct=direct;v->packets++;
    if(report_fix(gt+1,info,&v->lat,&v->lon,v->sym,&v->motion)){v->mapped=true;v->fix=v->last;}
    if(target(info,dest))remember("RF",src,info);
    xSemaphoreGive(lock);

    return true;
}
static void internet(char *line){
    if(!*line||*line=='#')return;
    char *gt=strchr(line,'>'),*colon=strchr(line,':');
    if(!gt||!colon||gt>=colon||gt-line>9)return;
    *gt=0;*colon=0;
    char *path=gt+1,*info=colon+1,dest[10];
    if(!address(line)||!strcmp(line,cfg.call)||!strncmp(line,"NOCALL",6))return;
    bool net=strstr(path,",TCPIP")||strstr(path,",TCPXX");
    bool msg=target(info,dest);
    xSemaphoreTake(lock,portMAX_DELAY);
    Station *src=station(line,false);
    if(net&&src)src->net=now()+1;
    Station *to=msg?station(dest,false):NULL;
    bool allow=to&&recent(to->direct)&&!recent(to->net)&&(!src||!recent(src->direct));
    if(msg&&(!strcmp(dest,cfg.call)||allow))remember("IS",line,info);
    xSemaphoreGive(lock);
    if(!msg||!cfg.down||!allow||!strcmp(dest,cfg.call)||strstr(path,"TCPXX")||
       strstr(path,"NOGATE")||strstr(path,"RFONLY")||strstr(path,",qAX")||info[11]=='?')return;
    char *comma=strchr(path,',');if(comma)*comma=0;
    if(!address(path)||strlen(info)>90)return;
    char s[180];snprintf(s,sizeof s,"}%s>%s,TCPIP,%s*:%s",line,path,cfg.call,info);
    static char prior[8][180];static unsigned times[8],idx;
    for(int i=0;i<8;i++)if(!strcmp(s,prior[i])&&now()-times[i]<30)return;
    if(send_info(s,"IS -> RF")){strcpy(prior[idx],s);times[idx]=now();idx=(idx+1)%8;}
}
static esp_err_t ota(httpd_req_t *r){
    const esp_partition_t *part=esp_ota_get_next_update_partition(NULL);
    if(!part||r->content_len>part->size||r->content_len<1024)return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Size");
    uint8_t buf[2048];size_t left=r->content_len,off=0;
    esp_ota_handle_t h;
    updating=true;
    if(esp_ota_begin(part,left,&h)!=ESP_OK)goto fail;
    while(left){
        int n=httpd_req_recv(r,(char*)buf+off,(left<sizeof(buf)-off?left:sizeof(buf)-off));
        if(n<=0){esp_ota_abort(h);goto fail;}
        off+=n;left-=n;
        if(off<sizeof buf&&left)continue;
        if(esp_ota_write(h,buf,off)!=ESP_OK){esp_ota_abort(h);goto fail;}
        off=0;
    }
    esp_app_desc_t desc;
    const char *version=esp_app_get_description()->version;
    size_t prefix=strcspn(version,"-");
    if(esp_ota_end(h)!=ESP_OK||esp_ota_get_partition_description(part,&desc)!=ESP_OK||
       prefix>=sizeof desc.version-1||strncmp(desc.version,version,prefix+1)||
       strncmp(desc.project_name,esp_app_get_description()->project_name,sizeof desc.project_name)||
       esp_ota_set_boot_partition(part)!=ESP_OK)goto fail;
    httpd_resp_sendstr(r,"OK");vTaskDelay(pdMS_TO_TICKS(700));esp_restart();
fail:
    updating=false;return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"OTA error");
}
