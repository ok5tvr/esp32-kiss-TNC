#include "bulletins.h"
static Board board;
#include "tx.h"
#include "motion.h"
#include "usb/usb_host.h"
#include "usb/cdc_acm_host.h"
#include "esp_ota_ops.h"
#include "esp_app_desc.h"

static atomic_uint txok,txfail;
static atomic_bool updating;
typedef struct {char call[10];int dbm;unsigned direct,net;double lat,lon;bool mapped,last_direct,fix_direct;char sym[3];unsigned packets,last,fix;Motion motion;} Station;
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
#include "scheduler.h"
#include "archive.inc"
#include "coverage.inc"
static Scheduler sched_tx;
static atomic_uint digi_tx,digi_dup,last_rx,last_digi,usb_fail,usb_runs,port_resets;
static atomic_uint wifi_drops,beat_radio,beat_host,beat_tele,beat_net;
static atomic_bool paused,reopen,reset_port;
static unsigned milliseconds(void){return esp_timer_get_time()/1000;}
static bool submit(Job *j,const char *label){
    if(!cfg.tx||usb_state!=1||updating||paused)return false;
    snprintf(j->tx.label,sizeof j->tx.label,"%s",label);j->ms=milliseconds();
    xSemaphoreTake(lock,portMAX_DELAY);
    bool ok=!paused&&usb_state==1&&enqueue(&sched_tx,j);
    xSemaphoreGive(lock);
    if(!ok)txfail++;
    return ok;
}
#include "qth17.h"
#include "tracker.inc"
#include "paths.inc"
#include "ops17.inc"
static bool target(const char *info,char *dest);
#include "rc_gate.inc"
static void digi_receive(const uint8_t *p,size_t n,unsigned id){
    static DigiCache cache;
    if(!cfg.tx||paused||!digi19())return;
    Job j={.rxid=id};
    size_t pos=route_read(&j.route,p,n);
    if(!pos){record("SKIP","AX.25 / UI");return;}
    unsigned key=digi_key(p,pos,n),ts=now();
    check17(&j.route,key,ts);
    if(digi_seen(&cache,key,ts)){
        xSemaphoreTake(lock,portMAX_DELAY);
        bool cancelled=cancel_job(&sched_tx,key,j.route.used);
        xSemaphoreGive(lock);
        digi_dup++;record(cancelled?"CANCEL":"DUPE",j.route.src);return;
    }
    DigiPolicy policy={cfg.w1,cfg.wide,cfg.w2,cfg.direct};
    unsigned m=mode19;
    if(m==R_FILL)policy=(DigiPolicy){.fill=cfg.w1};
    if(m==R_WIDE)policy=(DigiPolicy){.wide=cfg.wide};
    if(!digi_build(&j.tx,p,n,cfg.call,policy,&j.key)){
        const char *why="PATH";
        if(ax_equal(p+8,cfg.call))why="OWN";
        else if(j.route.used==j.route.count)why="NO HOP";
        for(unsigned i=0;i<j.route.count;i++){
            uint8_t *a=j.route.path+i*7;
            if(ax_equal(a,"TCPIP")||ax_equal(a,"TCPXX"))why="INET";
            if(i!=j.route.used&&ax_equal(a,cfg.call))why="LOOP";
        }
        record(why,j.route.src);return;
    }
    if(submit(&j,"DIGI"))digi_mark(&cache,key,ts);
    else record("TX BLOCK/FULL",j.route.src);
}
static bool send_info(const char *s,const char *label){
    Job j={.priority=!strcmp(label,"Message")?Q_MSG:!strcmp(label,"IS -> RF")?Q_IS:
        !strcmp(label,"Beacon")?Q_BCN:Q_TEL};
    return originate(&j.tx,cfg.call,s)&&submit(&j,label);
}
static bool beacon(void){
    if(cfg.gps>=2)return track18(true);
    if(!cfg.loc)return false;
    char s[140];
    beacon_info(s,sizeof s,cfg.lat,cfg.lon,cfg.sym,cfg.comment);
    return send_info(s,"Beacon");
}
void purge_tx(void){
    xSemaphoreTake(lock,portMAX_DELAY);sched_tx.count=0;xSemaphoreGive(lock);
}
esp_err_t send_link16(cdc_acm_dev_hdl_t,uint8_t*,unsigned,unsigned);
void pump_tx(cdc_acm_dev_hdl_t dev){
    static unsigned period,errors;
    if(updating||paused)return;
    if(cfg.tx&&cfg.gps>=2)track18(false);
    if(cfg.tx&&cfg.gps<2&&cfg.auto_bc&&now()>=period){
        if(!period)period=now()+30;
        else period=now()+(beacon()?cfg.minutes*60:10);
    }
    Job j;
    xSemaphoreTake(lock,portMAX_DELAY);
    bool ok=dequeue(&sched_tx,milliseconds(),cfg.gap,cfg.limit,&j);
    xSemaphoreGive(lock);
    if(!ok)return;
    if(paused||updating){state22(j.trace,"BLOCK",NULL);return;}
    if((j.priority==Q_DIGI&&!digi19())||(j.priority==Q_IS&&!down19()))return;
    bool tracker=j.priority==Q_BCN&&j.rxid;
    if(tracker&&(!fresh18(fix18(),now())||now()+1-j.rxid>=6))return;
    esp_err_t e=send_link16(dev,j.tx.data,j.tx.len,sizeof j.tx.data);
    state22(j.trace,e==ESP_OK?"TNC":"TNC ERR",NULL);
    if(e==ESP_OK){
        errors=0;sent17(&j);rgb_signal(j.priority==Q_DIGI?RGB_DIGI:RGB_TX);
        if(tracker){sent18=now()+1;heading18=j.key/100.0-1;}
        if(j.priority==Q_DIGI){digi_tx++;last_digi=now()+1;cover_tx(j.route);}
        txok++;record("TNC TX",j.tx.label);
    }else{
        txfail++;usb_fail++;record("TNC ERROR",esp_err_to_name(e));
        if(++errors>=3){errors=0;reopen=true;}
    }
}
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
static bool from_rf(Frame *f,const uint8_t *p,size_t n,int dbm){
    char src[10]={0},dest[10];
    const char *gt=strchr(f->line,'>');
    memcpy(src,f->line,gt-f->line);
    if(!strcmp(src,cfg.call))return false;
    char *info=strchr(f->line,':')+1;
    if(down19()&&cfg.tx)strstr(f->line,",qAO,")[3]='R';
    bool direct=true;
    for(unsigned i=14;!(p[i]&1);i+=7)if(p[i+7]&128)direct=false;
    xSemaphoreTake(lock,portMAX_DELAY);
    Station *v=station(src,true);
    if(direct)v->direct=now()+1;
    v->dbm=dbm;v->last=now();v->last_direct=direct;v->packets++;
    bool fix=report_fix(gt+1,info,&v->lat,&v->lon,v->sym,&v->motion);
    if(fix){v->fix_direct=direct;v->mapped=true;v->fix=v->last;}
    if(!bulletin_store(&board,src,info,"RF",now())&&target(info,dest))remember("RF",src,info);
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
    if(!strstr(path,"TCPXX")&&!strstr(path,",qAX")&&take19(line,info,true))return;
    size_t dn=strcspn(path,",");
    if(dn&&dn<10){char app[10]={0};memcpy(app,path,dn);learn18(line,app,info,NULL);}
    bool net=strstr(path,",TCPIP")||strstr(path,",TCPXX");
    bool msg=target(info,dest);
    xSemaphoreTake(lock,portMAX_DELAY);
    Station *src=station(line,false);
    if(net&&src)src->net=now()+1;
    if(bulletin_store(&board,line,info,"APRS-IS",now())){
        xSemaphoreGive(lock);return;
    }
    Station *to=msg?station(dest,false):NULL;
    bool allow=to&&recent(to->direct)&&!recent(to->net)&&(!src||!recent(src->direct));
    if(msg&&(!strcmp(dest,cfg.call)||allow))remember("IS",line,info);
    xSemaphoreGive(lock);
    if(!msg||!down19()||!allow||!strcmp(dest,cfg.call)||strstr(path,"TCPXX")||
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
    updating=true;purge_tx();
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
