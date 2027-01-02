#include "igate_page.h"
#include "gate.h"
#include "link.h"
#include <stdatomic.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_wifi.h"
#include "esp_http_server.h"
#include "nvs_flash.h"
#include "esp_system.h"
#include "lwip/sockets.h"
#include "lwip/netdb.h"
#include "cJSON.h"
#include <errno.h>

typedef struct {
    char ssid[33],pwd[64],call[10],pass[6],host[81];
    int port;
    bool enabled;
    bool tx,w1,w2,down,loc,auto_bc;
    int minutes;
    double lat,lon;
    char sym[3],comment[51];
    // Keep v0.4 members at the same offsets. tmin starts on the old struct boundary.
    _Alignas(8) int tmin;
    bool trf,tis;
    _Alignas(8) bool voltage;
    _Alignas(8) bool wide;
    bool direct;
    _Alignas(8) int gap,limit;
    char backup[81];
    _Alignas(8) char ntp[81];
    bool ramOnly;
    _Alignas(8) Link tnc;
    _Alignas(8) int gps,gbaud;
    _Alignas(8) int rgb;
    _Alignas(8) int brightness;
    _Alignas(8) int gpath;
} Config;
static Config cfg={.brightness=8,.gbaud=9600,.tnc={.baud=115200,.reconnect=true},.ntp="pool.ntp.org",.gap=1200,.limit=20,.host="rotate.aprs2.net",.minutes=30,.tmin=30,.sym="/#",.port=14580};
const Link *link_config16(void){return &cfg.tnc;}
void link_stats16(cJSON*);
static nvs_handle_t nv;
static char key[17],history[12][440];
static unsigned head;
static char packets17[10][144];
static unsigned count17;
static SemaphoreHandle_t lock;
static QueueHandle_t queue;
atomic_int usb_state;
static atomic_uint ip,total,tests,sent,blocked,duplicates,dropped;
static _Atomic(const char*) status="Vypnuto";
static atomic_bool online;
static atomic_bool ready;
static unsigned now(void){return esp_timer_get_time()/1000000;}
static void record(const char *label,const char *s){
    xSemaphoreTake(lock,portMAX_DELAY);
    char *r=history[head++%12];
    int j=snprintf(r,440,"%us  %s  ",now(),label);
    while(*s && *s!='\r' && *s!='\n' && j<439){
        r[j++]=(*s>=32&&*s<127)?*s:'.';
        s++;
    }
    r[j]=0;
    if(!strcmp(label,"RX"))snprintf(packets17[count17++%10],144,"%.143s",r);
    xSemaphoreGive(lock);
}
#include "rgb.inc"
#include "radio.inc"
#include "remote.inc"
#include "metrics.inc"
#include "telemetry.inc"
static bool field(cJSON *,const char *,char *,size_t,bool);
#include "objects.inc"
#include "rc19.inc"
void radio_frame(const uint8_t *p,size_t n,bool test,int dbm){
    static struct {unsigned hash,at;} seen[48];
    static unsigned cursor;
    total++;
    if(test){tests++;record("TEST","PASS - Fusion USB RX");return;}
    last_rx=now()+1;
    unsigned id=observe18(p,n,dbm);
    if(id)rgb_signal(RGB_RX);
    if(id&&rf19(p,n))return;
    digi_receive(p,n,id);
    observe_rf(p,n);
    Frame f={.at=now()};
    if(!convert(&f,p,n,cfg.call[0]?cfg.call:"LOCAL")){blocked++;return;}
    for(int j=0;j<48;j++)
        if(seen[j].hash==f.hash&&f.at-seen[j].at<30){duplicates++;return;}
    seen[cursor].hash=f.hash;seen[cursor].at=f.at;cursor=(cursor+1)%48;
    if(!from_rf(&f,p,n,dbm))return;
    accepted_rf++;
    track_source(f.line);
    record("RX",f.line);
    if(igate19()&&(!online||!xQueueSend(queue,&f,0)))dropped++;
}
static bool write_all(int fd,const char *s){
    size_t left=strlen(s);
    while(left){
        int n=send(fd,s,left,0);
        if(n<=0)return false;
        left-=n;s+=n;
    }
    return true;
}
static void session(int fd){
    char buf[256],line[520];
    snprintf(buf,sizeof buf,"user %s pass %s vers OK5TVR 0.22.2\r\n",cfg.call,cfg.pass);
    status="Přihlášení";
    if(!write_all(fd,buf))return;
    unsigned start=now(),last=start,ping=start,k=0;
    while(ip){
        beat_net=now();
        if(!online&&now()-start>20)return;
        if(now()-last>120)return;
        if(now()-ping>=30){
            if(!write_all(fd,"# keepalive\r\n"))return;
            ping=now();
        }
        int n=recv(fd,buf,sizeof buf,MSG_DONTWAIT);
        if(!n||(n<0&&errno!=EAGAIN&&errno!=EWOULDBLOCK))return;
        if(n>0)last=now();
        for(int i=0;i<n;i++){
            if(buf[i]=='\r')continue;
            if(buf[i]!='\n'){
                if(k>=sizeof line-1||!buf[i])return;
                line[k++]=buf[i];continue;
            }
            line[k]=0;k=0;
            if(online)internet(line);
            else if(!strncmp(line,"# logresp ",10)){
                if(!verified(line,cfg.call)){status="Přihlášení odmítnuto";return;}
                online=true;status="Ověřeno";
            }
        }
        Frame f;
        if(online&&xQueueReceive(queue,&f,pdMS_TO_TICKS(150))){
            if(!igate19()&&!f.local19){dropped++;continue;}
            if(now()-f.at>8){state22(f.trace,"NO TX",NULL);dropped++;continue;}
            if(!write_all(fd,f.line)){state22(f.trace,"IS ERR",NULL);dropped++;return;}
            state22(f.trace,"IS TX",NULL);
            sent++;record("IS",f.line);
        }else if(!online)vTaskDelay(pdMS_TO_TICKS(150));
    }
}
static void worker(void *arg){
    bool fallback=false;
    for(;;){
        beat_net=now();
        if(!ip){status="Čekám na Wi-Fi";vTaskDelay(pdMS_TO_TICKS(1500));continue;}
        status="Připojování";
        struct addrinfo hints={.ai_family=AF_INET,.ai_socktype=SOCK_STREAM},*res=NULL;
        char port[12];snprintf(port,sizeof port,"%d",cfg.port);
        backup_active=fallback&&cfg.backup[0];
        const char *host=backup_active?cfg.backup:cfg.host;
        fallback=!fallback;
        if(!getaddrinfo(host,port,&hints,&res)){
            int fd=socket(AF_INET,SOCK_STREAM,0);
            if(fd>=0){
                struct timeval tv={.tv_sec=6};
                setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof tv);
                if(!connect(fd,res->ai_addr,res->ai_addrlen)){tcp17=true;session(fd);tcp17=false;}
                online=false;close(fd);
                dropped+=uxQueueMessagesWaiting(queue);xQueueReset(queue);
            }
            freeaddrinfo(res);
        }
        if(strcmp(status,"Přihlášení odmítnuto"))status="Odpojeno";
        vTaskDelay(pdMS_TO_TICKS(30000));
    }
}
static void wifi_event(void *arg,esp_event_base_t base,int32_t id,void *data){
    if(base==IP_EVENT){
        ip_event_got_ip_t *e=data;ip=e->ip_info.ip.addr;
        printf("Web http://" IPSTR "/\n",IP2STR(&e->ip_info.ip));
    }else if(id==WIFI_EVENT_STA_DISCONNECTED||id==WIFI_EVENT_STA_START){
        if(id==WIFI_EVENT_STA_DISCONNECTED)wifi_drops++;
        ip=0;if(ready)esp_wifi_connect();
    }
}
static esp_err_t page(httpd_req_t *r){
    httpd_resp_set_type(r,"text/html; charset=utf-8");
    httpd_resp_set_hdr(r,"X-Frame-Options","DENY");
    return httpd_resp_sendstr(r,(const char*)html);
}
static bool field(cJSON *j,const char *name,char *out,size_t cap,bool secret){
    const char *s=cJSON_GetStringValue(cJSON_GetObjectItem(j,name));
    if(!s||strlen(s)>=cap||strpbrk(s,"\r\n"))return false;
    if(!secret||*s)strcpy(out,s);
    return true;
}
static bool tracker_config(cJSON *j,Config *c){
    double gps=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"gps"));
    double baud=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"gbaud"));
    if(!(gps>=0&&gps<=3&&gps==floor(gps))||
       !(baud==4800||baud==9600||baud==38400||baud==115200))return false;
    if(cJSON_HasObjectItem(j,"gpath")){
        double path=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"gpath"));
        if(!(path>=0&&path<=3&&path==floor(path)))return false;
        c->gpath=(int)path;
    }
    c->gps=gps;c->gbaud=baud;
    if(gps>=2){
        c->auto_bc=false;
        if(!c->tx)c->gps=1;
    }
    return true;
}
static esp_err_t save_config(httpd_req_t *r,const Config *next){
    if(nvs_set_blob(nv,"cfg184",next,sizeof *next)!=ESP_OK||nvs_commit(nv)!=ESP_OK)
        return httpd_resp_send_500(r);
    httpd_resp_sendstr(r,"OK");vTaskDelay(pdMS_TO_TICKS(700));esp_restart();
    return ESP_OK;
}
static bool read_config(cJSON *j,Config *c){
    if(!j)return false;
    cJSON *port=cJSON_GetObjectItem(j,"port");
    if(!cJSON_IsNumber(port)||port->valueint<1||port->valueint>65535)return false;
    c->port=port->valueint;c->enabled=cJSON_IsTrue(cJSON_GetObjectItem(j,"enabled"));
    if(!field(j,"ssid",c->ssid,sizeof c->ssid,false)||
       !field(j,"pwd",c->pwd,sizeof c->pwd,true)||
       !field(j,"host",c->host,sizeof c->host,false)||
       !field(j,"call",c->call,sizeof c->call,false)||
       !field(j,"pass",c->pass,sizeof c->pass,true))return false;
    if((c->ssid[0]?strlen(c->pwd)<8:c->enabled)||!c->host[0]||
       strspn(c->host,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-")!=strlen(c->host))return false;
    if(c->call[0]&&!address(c->call))return false;
    if(!field(j,"sym",c->sym,sizeof c->sym,false)||!aprs_symbol(c->sym)||
        !field(j,"comment",c->comment,sizeof c->comment,false))return false;
#define FLAG(name) c->name=cJSON_IsTrue(cJSON_GetObjectItem(j,#name))
    FLAG(tx);FLAG(wide);FLAG(direct);FLAG(w1);FLAG(w2);FLAG(down);FLAG(loc);FLAG(auto_bc);
    c->lat=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"lat"));
    c->lon=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"lon"));
    double minutes=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"minutes"));
    if(!(fabs(c->lat)<=90&&fabs(c->lon)<=180&&minutes>=5&&minutes<=180))return false;
    c->minutes=(int)minutes;
    double gap=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"gap")),limit=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"limit"));
    if(!(gap>=500&&gap<=4000&&limit>=1&&limit<=60))return false;
    c->gap=(int)gap;c->limit=(int)limit;
    if(!field(j,"backup",c->backup,sizeof c->backup,false)||strspn(c->backup,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-")!=strlen(c->backup))return false;
    if(c->tx&&(!c->call[0]||!strncmp(c->call,"NOCALL",6)))return false;
    if(!field(j,"ntp",c->ntp,sizeof c->ntp,false)||!c->ntp[0]||
       strspn(c->ntp,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-")!=strlen(c->ntp))return false;
    double mode16=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"tncMode"));
    double baud16=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"baud"));
    double port16=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"kport"));
    if(!(mode16>=0&&mode16<=3&&port16>=0&&port16<=15&&baud16>=9600&&baud16<=115200)
       ||mode16!=floor(mode16)||port16!=floor(port16)||baud16!=floor(baud16))return false;
    c->tnc.mode=mode16;c->tnc.baud=baud16;c->tnc.kport=port16;
    c->tnc.reconnect=cJSON_IsTrue(cJSON_GetObjectItem(j,"reconnect"));
    if(!valid_link(&c->tnc))return false;
    if(!tracker_config(j,c))return false;
    double rgb=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"rgb"));
    if(!(rgb==0||rgb==48||rgb==38))return false;
#ifdef OK5TVR_OTG_BOARD
    rgb=0;
#endif
    c->rgb=rgb;
    double level=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"brightness"));
    if(!valid_brightness(level))return false;
    c->brightness=(int)level;
    FLAG(ramOnly);
    FLAG(voltage);FLAG(trf);FLAG(tis);
    double interval=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"tmin"));
    if(!(interval>=5&&interval<=180)||(c->trf&&!c->tx)||(c->tis&&!c->enabled))return false;
    c->tmin=(int)interval;
    if(!c->tx)c->wide=c->direct=c->down=c->w1=c->w2=c->auto_bc=false;
    if((c->down&&!c->enabled)||(c->auto_bc&&!c->loc))return false;
    return !c->enabled||(c->call[0]&&strncmp(c->call,"NOCALL",6)&&c->pass[0]&&
        strspn(c->pass,"0123456789")==strlen(c->pass)&&atoi(c->pass)<=32767);
}
static esp_err_t api(httpd_req_t *r){
    char token[18];
    if(httpd_req_get_hdr_value_str(r,"X-Key",token,sizeof token)!=ESP_OK||strcmp(token,key))
        return httpd_resp_send_err(r,HTTPD_403_FORBIDDEN,"Key");
    httpd_resp_set_hdr(r,"Cache-Control","no-store");
    if(!strcmp(r->uri,"/paths"))return paths_http18(r);
    if(!strcmp(r->uri,"/stats"))return archive_http(r);
    if(!strcmp(r->uri,"/coverage"))return coverage_json(r);
    if(!strcmp(r->uri,"/history"))return metrics_json(r);
    if(!strcmp(r->uri,"/ota"))return ota(r);
    if(r->method==HTTP_POST){
        char b[2048];int k=0;
        if(!r->content_len||r->content_len>=sizeof b)return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Config");
        while(k<r->content_len){
            int n=httpd_req_recv(r,b+k,r->content_len-k);
            if(n<=0)return ESP_FAIL;
            k+=n;
        }
        b[k]=0;Config next=cfg;
        cJSON *j=cJSON_Parse(b);
        if(!strcmp(r->uri,"/control")){
            const char *op=cJSON_GetStringValue(cJSON_GetObjectItem(j,"op"));
            if(op&&!strcmp(op,"objects")){esp_err_t e=web22(r,j);cJSON_Delete(j);return e;}
            if(op&&!strcmp(op,"rc19")){esp_err_t e=web19(r,j);cJSON_Delete(j);return e;}
            if(op&&!strcmp(op,"tracker")){
                bool ok=tracker_config(j,&next)&&(cfg.tx||cJSON_GetNumberValue(cJSON_GetObjectItem(j,"gps"))<2);
                if(ok&&next.gps==3){
                    double interval=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"minutes"));
                    ok=interval>=5&&interval<=180&&interval==floor(interval);
                    if(ok)next.minutes=(int)interval;
                }
                cJSON_Delete(j);
                if(!ok)
                    return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Tracker");
                return save_config(r,&next);
            }
            if(op&&!strcmp(op,"rgbTest")){esp_err_t e=rgb_test(r,j);cJSON_Delete(j);return e;}
            if(op&&!strcmp(op,"place")){esp_err_t e=place18(r,j);cJSON_Delete(j);return e;}
            if(op&&!strcmp(op,"clock")){
                double utc=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"utc"));
                cJSON_Delete(j);
                if(ntp_at||!(utc>=1704067200&&utc<4102444800))return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Clock");
                origin15=(unsigned)utc-now();
                return httpd_resp_sendstr(r,"OK");
            }
            esp_err_t res=control(r,cJSON_GetStringValue(cJSON_GetObjectItem(j,"op")));
            cJSON_Delete(j);return res;
        }
        if(!strcmp(r->uri,"/send")){
            char dest[10],msg[68],info[96];bool ok=false;
            if(j&&cJSON_IsTrue(cJSON_GetObjectItem(j,"telemetry"))){
                ok=!updating&&((cfg.trf&&usb_state==1)||(cfg.tis&&online));
                if(ok)request_sample=true;
            }else if(j&&cJSON_IsTrue(cJSON_GetObjectItem(j,"beacon")))ok=beacon();
            else if(j&&field(j,"dest",dest,sizeof dest,false)&&address(dest)&&
                field(j,"msg",msg,sizeof msg,false)&&*msg&&!strpbrk(msg,"{|~")){
                snprintf(info,sizeof info,":%-9s:%s",dest,msg);
                ok=send_info(info,"Message");
                if(ok){xSemaphoreTake(lock,portMAX_DELAY);if(!bulletin_store(&board,cfg.call,info,"TX",now()))remember("TX",cfg.call,info);xSemaphoreGive(lock);}
            }
            cJSON_Delete(j);
            if(!ok)return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"TX");
            return httpd_resp_sendstr(r,"OK");
        }
        bool ok=read_config(j,&next);cJSON_Delete(j);
        if(!ok)return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Config");
        return save_config(r,&next);
    }
    cJSON *j=cJSON_CreateObject();
    if(!j)return httpd_resp_send_500(r);
    esp_ip4_addr_t addr={.addr=ip};char s[20];
    snprintf(s,sizeof s,IPSTR,IP2STR(&addr));
    cJSON_AddStringToObject(j,"ip",s);
    cJSON_AddStringToObject(j,"is",status);
    cJSON_AddStringToObject(j,"ssid",cfg.ssid);
    cJSON_AddStringToObject(j,"host",cfg.host);
    cJSON_AddStringToObject(j,"call",cfg.call);
    cJSON_AddNumberToObject(j,"port",cfg.port);
    cJSON_AddBoolToObject(j,"enabled",cfg.enabled);
    cJSON_AddNumberToObject(j,"usb",usb_state);
    cJSON_AddNumberToObject(j,"uptime",now());
    cJSON_AddNumberToObject(j,"tncMode",cfg.tnc.mode);
    gps_status18(j);
    cJSON_AddNumberToObject(j,"brightness",cfg.brightness);
    cJSON_AddNumberToObject(j,"rgb",cfg.rgb);
    cJSON_AddBoolToObject(j,"rgbReady",rgb_ready);
#ifdef OK5TVR_OTG_BOARD
    cJSON_AddBoolToObject(j,"rgbDisabled",true);
#endif
    cJSON_AddNumberToObject(j,"baud",cfg.tnc.baud);
    cJSON_AddNumberToObject(j,"kport",cfg.tnc.kport);
    cJSON_AddBoolToObject(j,"reconnect",cfg.tnc.reconnect);
    link_stats16(j);
    ops_json17(j);diagnostics(j);archive_status(j);
    unsigned unique24=0;
    xSemaphoreTake(lock,portMAX_DELAY);
    unsigned stamp=now()+1;
    for(int z=0;z<128;z++)if(heard[z].last&&stamp-heard[z].last<86400)unique24++;
    xSemaphoreGive(lock);
    cJSON_AddNumberToObject(j,"unique24",unique24);
#define STAT(x) cJSON_AddNumberToObject(j,#x,x)
    STAT(total);STAT(tests);STAT(sent);STAT(duplicates);STAT(blocked);STAT(dropped);
    STAT(digi_tx);STAT(digi_dup);STAT(txok);STAT(txfail);
#define BOOL(x) cJSON_AddBoolToObject(j,#x,cfg.x)
    BOOL(trf);BOOL(tis);STAT(tele_rf);STAT(tele_is);
    BOOL(voltage);STAT(mv);STAT(die10);STAT(distinct);
#ifdef OK5TVR_OTG_BOARD
    cJSON_AddTrueToObject(j,"builtin");
#endif
    cJSON_AddNumberToObject(j,"tmin",cfg.tmin);
    BOOL(tx);BOOL(wide);BOOL(direct);BOOL(w1);BOOL(w2);BOOL(down);BOOL(loc);BOOL(auto_bc);
    cJSON_AddStringToObject(j,"sym",cfg.sym);cJSON_AddStringToObject(j,"comment",cfg.comment);
    cJSON_AddNumberToObject(j,"lat",cfg.lat);cJSON_AddNumberToObject(j,"lon",cfg.lon);
    cJSON_AddNumberToObject(j,"minutes",cfg.minutes);
    cJSON *list=cJSON_AddArrayToObject(j,"stations"),*mail=cJSON_AddArrayToObject(j,"mail");
    cJSON *a=cJSON_AddArrayToObject(j,"log");
    xSemaphoreTake(lock,portMAX_DELAY);
    cJSON_AddStringToObject(j,"sample",sample);
    cJSON *rx17=cJSON_AddArrayToObject(j,"lastPackets");
    for(unsigned i=0;i<10&&i<count17;i++)cJSON_AddItemToArray(rx17,cJSON_CreateString(packets17[(count17-1-i)%10]));
    for(int k=0;k<32;k++){
        Station *v=&stations[k];if(!v->packets)continue;
        cJSON *obj=cJSON_CreateObject();cJSON_AddItemToArray(list,obj);
        cJSON_AddStringToObject(obj,"call",v->call);
        cJSON_AddNumberToObject(obj,"age",now()-v->last);
        cJSON_AddNumberToObject(obj,"packets",v->packets);
        cJSON_AddBoolToObject(obj,"direct",v->last_direct);
        if(v->dbm)cJSON_AddNumberToObject(obj,"rfDbm",v->dbm);
        if(!v->mapped)continue;
        cJSON_AddStringToObject(obj,"sym",v->sym);
        cJSON_AddNumberToObject(obj,"fixage",now()-v->fix);
        cJSON_AddBoolToObject(obj,"fixDirect",v->fix_direct);
        if(isfinite(v->motion.kmh))cJSON_AddNumberToObject(obj,"kmh",v->motion.kmh);
        if(isfinite(v->motion.course))cJSON_AddNumberToObject(obj,"course",v->motion.course);
        if(isfinite(v->motion.metres))cJSON_AddNumberToObject(obj,"alt",v->motion.metres);
        if(v->motion.mice)cJSON_AddBoolToObject(obj,"mice",true);
        if(v->motion.ambiguous)cJSON_AddBoolToObject(obj,"approx",true);
        cJSON_AddNumberToObject(obj,"lat",v->lat);cJSON_AddNumberToObject(obj,"lon",v->lon);
    }
    for(unsigned k=0;k<mi&&k<16;k++)cJSON_AddItemToArray(mail,cJSON_CreateString(messages[(mi-1-k)%16]));
    cJSON *bulletins=cJSON_AddArrayToObject(j,"bulletins");
    for(unsigned i=0;i<board.count;i++){
        const Bulletin *b=board.rows+i;
        cJSON *row=cJSON_CreateObject();
        cJSON_AddItemToArray(bulletins,row);
        cJSON_AddStringToObject(row,"sender",b->sender);
        cJSON_AddStringToObject(row,"id",b->id);
        cJSON_AddStringToObject(row,"text",b->text);
        cJSON_AddStringToObject(row,"via",b->via);
        cJSON_AddNumberToObject(row,"age",now()-b->at);
        cJSON_AddNumberToObject(row,"serial",b->serial);
    }
    for(unsigned i=0;i<12&&i<head;i++)cJSON_AddItemToArray(a,cJSON_CreateString(history[(head-1-i)%12]));
    xSemaphoreGive(lock);
    char *body=cJSON_PrintUnformatted(j);cJSON_Delete(j);
    if(!body)return httpd_resp_send_500(r);
    httpd_resp_set_type(r,"application/json");
    esp_err_t e=httpd_resp_sendstr(r,body);free(body);return e;
}
void network_start(void){
    lock=xSemaphoreCreateMutex();queue=xQueueCreate(8,sizeof(Frame));
    ESP_ERROR_CHECK(lock&&queue?ESP_OK:ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(nvs_flash_init());ESP_ERROR_CHECK(nvs_open("igate03",NVS_READWRITE,&nv));
    remote_init();
    size_t n=sizeof cfg;
    Config saved={0};
    if((nvs_get_blob(nv,"cfg184",&saved,&n)==ESP_OK&&n==sizeof saved)||
       ((n=sizeof saved,nvs_get_blob(nv,"cfg182",&saved,&n)==ESP_OK)&&n==offsetof(Config,gpath))||
       ((n=sizeof saved,nvs_get_blob(nv,"cfg181",&saved,&n)==ESP_OK)&&n==offsetof(Config,brightness))||
       ((n=sizeof saved,nvs_get_blob(nv,"cfg18",&saved,&n)==ESP_OK)&&n==offsetof(Config,rgb))||
       ((n=sizeof saved,nvs_get_blob(nv,"cfg16",&saved,&n)==ESP_OK)&&n==offsetof(Config,gps))){
        if(n==offsetof(Config,gps)){saved.gps=0;saved.gbaud=9600;}
        if(n!=sizeof saved||saved.gpath<0||saved.gpath>3)saved.gpath=0;
        if(n<offsetof(Config,gpath)||!valid_brightness(saved.brightness))saved.brightness=8;
        if(n<offsetof(Config,brightness)||(saved.rgb!=48&&saved.rgb!=38))saved.rgb=0;
#ifdef OK5TVR_OTG_BOARD
        saved.rgb=0;
#endif
        cfg=saved;
        memset(cfg.tnc.reserved,0,sizeof cfg.tnc.reserved);
        if(!valid_link(&cfg.tnc)){
            // Retired profile 2: preserve QTH and networking, require explicit TX opt-in.
            cfg.tnc=(Link){.mode=MINI_CABLE,.baud=115200,.reconnect=true};
            cfg.tx=cfg.w1=cfg.w2=cfg.wide=cfg.direct=cfg.down=cfg.auto_bc=cfg.trf=false;
        }
    }
    else if((n=sizeof saved,nvs_get_blob(nv,"cfg15",&saved,&n)==ESP_OK)&&n==offsetof(Config,tnc))memcpy(&cfg,&saved,n);
    else if((n=sizeof saved,nvs_get_blob(nv,"cfg11",&saved,&n)==ESP_OK)&&n==offsetof(Config,ntp))memcpy(&cfg,&saved,n);
    else if((n=sizeof saved,nvs_get_blob(nv,"cfg7",&saved,&n)==ESP_OK)&&n==offsetof(Config,gap))memcpy(&cfg,&saved,n);
    else if((n=sizeof saved,nvs_get_blob(nv,"cfg6",&saved,&n)==ESP_OK)&&n==offsetof(Config,wide))memcpy(&cfg,&saved,n);
    else if((n=sizeof saved,nvs_get_blob(nv,"cfg5",&saved,&n)==ESP_OK)&&n==offsetof(Config,voltage))memcpy(&cfg,&saved,n);
    else if((n=sizeof saved,nvs_get_blob(nv,"cfg4",&saved,&n)==ESP_OK)&&n==offsetof(Config,tmin))
        memcpy(&cfg,&saved,n);
    else{
        n=sizeof saved;
        if(nvs_get_blob(nv,"cfg",&saved,&n)==ESP_OK&&n==((offsetof(Config,tx)+3)&~(size_t)3))
            memcpy(&cfg,&saved,offsetof(Config,tx));
    }
    archive_init();init18();rgb_init();
    ESP_ERROR_CHECK(esp_netif_init());ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_ap();esp_netif_create_default_wifi_sta();
    wifi_init_config_t init=WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT,ESP_EVENT_ANY_ID,wifi_event,NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT,IP_EVENT_STA_GOT_IP,wifi_event,NULL));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    n=sizeof key;
    if(nvs_get_str(nv,"key4",key,&n)!=ESP_OK){
        snprintf(key,sizeof key,"%08x%08x",(unsigned)esp_random(),(unsigned)esp_random());
        ESP_ERROR_CHECK(nvs_set_str(nv,"key4",key));ESP_ERROR_CHECK(nvs_commit(nv));
    }
    ESP_ERROR_CHECK(esp_wifi_stop());
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));
    wifi_config_t ap={.ap={.ssid="OK5TVR-iGate",.max_connection=3,.authmode=WIFI_AUTH_WPA2_PSK}};
    strcpy((char*)ap.ap.password,key);
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP,&ap));
    printf("AP OK5TVR-iGate http://192.168.4.1/ WiFi + Web KEY: %s\n",key);
    if(cfg.ssid[0]){
        wifi_config_t sta={0};memcpy(sta.sta.ssid,cfg.ssid,strlen(cfg.ssid));
        strcpy((char*)sta.sta.password,cfg.pwd);
        sta.sta.threshold.authmode=WIFI_AUTH_WPA2_PSK;
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA,&sta));ready=true;
    }
    ESP_ERROR_CHECK(esp_wifi_start());
    init19();
    init22();
    httpd_config_t h=HTTPD_DEFAULT_CONFIG();h.max_uri_handlers=10;h.stack_size=12288;h.max_open_sockets=4;h.lru_purge_enable=true;
    httpd_handle_t http;
    ESP_ERROR_CHECK(httpd_start(&http,&h));
    httpd_uri_t routes[]={{.uri="/",.method=HTTP_GET,.handler=page},
        {.uri="/paths",.method=HTTP_GET,.handler=api},
        {.uri="/stats",.method=HTTP_GET,.handler=api},
        {.uri="/coverage",.method=HTTP_GET,.handler=api},{.uri="/control",.method=HTTP_POST,.handler=api},
        {.uri="/ota",.method=HTTP_POST,.handler=api},{.uri="/send",.method=HTTP_POST,.handler=api},
        {.uri="/history",.method=HTTP_GET,.handler=api},
        {.uri="/api",.method=HTTP_GET,.handler=api},{.uri="/api",.method=HTTP_POST,.handler=api}};
    for(int i=0;i<10;i++)ESP_ERROR_CHECK(httpd_register_uri_handler(http,&routes[i]));
    ESP_ERROR_CHECK(xTaskCreate(telemetry_task,"telemetry",8192,NULL,2,NULL)==pdPASS?ESP_OK:ESP_ERR_NO_MEM);
    ESP_ERROR_CHECK(xTaskCreate(guard,"guard",4096,NULL,5,NULL)==pdPASS?ESP_OK:ESP_ERR_NO_MEM);
    if(cfg.enabled)ESP_ERROR_CHECK(xTaskCreate(worker,"aprs",10240,NULL,3,NULL)==pdPASS?ESP_OK:ESP_ERR_NO_MEM);
}
