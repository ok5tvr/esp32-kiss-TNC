#include "esp_heap_caps.h"
typedef struct {float lat,lon;char call[10];unsigned at;char kind;} Place18;
typedef struct {Route route;unsigned id,tx,echo;char via[10],dst[10];float lat,lon,rxlat,rxlon;int dbm;} Path18;
typedef struct {unsigned hour,rx,tx,confirmed,direct;} Hour18;
static Path18 *paths18;
static Place18 *places18,manual18[32];
static Hour18 hours18[24];
static unsigned cap18,count18,head18,ids18[64];
static bool ps18;
static void init18(void){
    paths18=heap_caps_calloc(2000,sizeof(Path18),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    ps18=paths18!=NULL;
    if(!ps18)paths18=calloc(100,sizeof(Path18));
    cap18=ps18?2000:paths18?100:0;
    count18=ps18?256:48;
    places18=heap_caps_calloc(count18,sizeof(Place18),(ps18?MALLOC_CAP_SPIRAM:MALLOC_CAP_INTERNAL)|MALLOC_CAP_8BIT);
    if(!places18)count18=0;
    size_t n=sizeof manual18;
    if(nvs_get_blob(nv,"places18",manual18,&n)!=ESP_OK||n!=sizeof manual18)memset(manual18,0,sizeof manual18);
    gps_init18();
}
static esp_err_t place18(httpd_req_t *r,cJSON *j){
    const char *name=cJSON_GetStringValue(cJSON_GetObjectItem(j,"call"));
    double x=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"lat")),y=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"lon"));
    bool del=cJSON_IsTrue(cJSON_GetObjectItem(j,"remove"));
    if(!name||!address(name)||(!del&&!(fabs(x)<=90&&fabs(y)<=180)))return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Position");
    Place18 tmp[32];memcpy(tmp,manual18,sizeof tmp);
    int slot=-1;
    for(int i=0;i<32;i++){
        if(!strcmp(tmp[i].call,name)){slot=i;break;}
        if(!tmp[i].kind)slot=i;
    }
    if(slot<0)return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Full");
    tmp[slot]=(Place18){0};
    if(!del){tmp[slot]=(Place18){.lat=x,.lon=y,.kind='M'};strcpy(tmp[slot].call,name);}
    if(memcmp(tmp,manual18,sizeof tmp)){
        if(nvs_set_blob(nv,"places18",tmp,sizeof tmp)!=ESP_OK||nvs_commit(nv)!=ESP_OK)return httpd_resp_send_500(r);
        memcpy(manual18,tmp,sizeof tmp);
    }
    return httpd_resp_sendstr(r,"OK");
}
static void learn18(const char *src,const char *dst,const char *info,Path18 *row){
    double x,y;Motion m;char sym[3];
    if(!report_fix(dst,info,&x,&y,sym,&m)||!(fabs(x)<=90&&fabs(y)<=180)||(x==0&&y==0))return;
    if(row){row->lat=x;row->lon=y;}
    xSemaphoreTake(lock,portMAX_DELAY);
    Place18 *b=NULL;
    for(unsigned i=0;i<count18;i++){
        Place18 *p=places18+i;
        if(!strcmp(p->call,src)){b=p;break;}
        if(!b||p->at<b->at)b=p;
    }
    if(b&&(row||b->kind!='R'||now()+1-b->at>3600)){
        *b=(Place18){.lat=x,.lon=y,.kind=row?'R':'I',.at=now()+1};
        strcpy(b->call,src);
    }
    xSemaphoreGive(lock);
}
static Hour18 *hour18(void){
    unsigned h=now()/3600;
    Hour18 *b=hours18+h%24;
    if(b->hour!=h)*b=(Hour18){.hour=h};
    return b;
}
static unsigned observe18(const uint8_t *p,size_t n,int dbm){
    Path18 a={.dbm=dbm};
    size_t pos=route_read(&a.route,p,n);
    if(!pos||n-pos-2>256)return 0;
    call_text(a.dst,p+1);
    char info[257]={0};memcpy(info,p+pos+2,n-pos-2);
    if(cfg.gps>=2){
        Fix18 local=fix18();
        if(fresh18(local,now())){a.rxlat=local.lat;a.rxlon=local.lon;}
    }else if(cfg.loc){a.rxlat=cfg.lat;a.rxlon=cfg.lon;}
    learn18(a.route.src,a.dst,info,&a);
    xSemaphoreTake(lock,portMAX_DELAY);
    Hour18 *h=hour18();h->rx++;h->direct+=!a.route.used;
    a.route.at=now();a.id=++head18;
    if(cap18)paths18[a.id%cap18]=a;
    xSemaphoreGive(lock);
    return a.id;
}
static void mark18(unsigned id,const char *via){
    if(via)hour18()->confirmed++;else hour18()->tx++;
    if(!cap18||!id)return;
    Path18 *p=paths18+id%cap18;
    if(p->id!=id)return;
    if(via){p->echo=now()+1;strcpy(p->via,via);}
    else p->tx=now()+1;
}
// HTTP task serializes consecutive snapshots, with no socket I/O under RX lock.
static esp_err_t paths_http18(httpd_req_t *r){
    char buf[2048];
    unsigned rx=0,tx=0,direct=0,echo=0;
    xSemaphoreTake(lock,portMAX_DELAY);
    unsigned head=head18,t=now();
    for(int i=0;i<24;i++){
        Hour18 h=hours18[i];
        if(t/3600-h.hour<24){rx+=h.rx;direct+=h.direct;tx+=h.tx;echo+=h.confirmed;}
    }
    xSemaphoreGive(lock);
    httpd_resp_set_type(r,"application/json");
    int len=snprintf(buf,sizeof buf,"{\"now\":%u,\"cap\":%u,\"psram\":%u,\"rx\":%u,\"direct\":%u,\"tx\":%u,\"echo\":%u,\"db\":[",t,cap18,ps18?(unsigned)heap_caps_get_total_size(MALLOC_CAP_SPIRAM):0,rx,direct,tx,echo);
    const char *sep="";
    for(unsigned i=0;i<count18+32;i++){
        xSemaphoreTake(lock,portMAX_DELAY);
        Place18 p=i<count18?places18[i]:manual18[i-count18];
        xSemaphoreGive(lock);
        if(!p.kind||(p.kind!='M'&&t+1-p.at>=86400))continue;
        len+=snprintf(buf+len,sizeof buf-len,"%s[\"%s\",%.6f,%.6f,\"%c\"]",sep,p.call,p.lat,p.lon,p.kind);
        sep=",";
        if(len>1500){if(httpd_resp_send_chunk(r,buf,len)!=ESP_OK)return ESP_FAIL;len=0;}
    }
    len+=snprintf(buf+len,sizeof buf-len,"],\"rows\":[");sep="";
    for(unsigned i=0;i<cap18&&i<head;i++){
        xSemaphoreTake(lock,portMAX_DELAY);
        Path18 a=paths18[(head-i)%cap18];
        xSemaphoreGive(lock);
        if(a.id!=head-i||t-a.route.at>=86400)continue;
        char path[112],after[112]="";
        path_text(&a.route,false,path);
        if(a.tx)path_text(&a.route,true,after);
        len+=snprintf(buf+len,sizeof buf-len,"%s[%u,%u,\"%s\",\"%s\",\"%s\",%u,%d,%u,%u,\"%s\",%.6f,%.6f,\"%s\",%.6f,%.6f]",
            sep,a.id,a.route.at,a.route.src,a.dst,path,a.route.used,a.dbm,a.tx,a.echo,a.via,a.lat,a.lon,after,a.rxlat,a.rxlon);
        sep=",";
        if(len>1500){if(httpd_resp_send_chunk(r,buf,len)!=ESP_OK)return ESP_FAIL;len=0;}
    }
    len+=snprintf(buf+len,sizeof buf-len,"]}");
    if(httpd_resp_send_chunk(r,buf,len)!=ESP_OK)return ESP_FAIL;
    return httpd_resp_send_chunk(r,NULL,0);
}
