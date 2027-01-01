// Fixed RAM footprint. Each bucket covers one hour from boot.
typedef struct {
    unsigned hour,rx,direct,tx,dup;
    unsigned sector[36],distance,positions,azimuth;
    char far[10];
} Bucket;
static Bucket hours[24],lifetime;
static Route routes[100];
static unsigned routed;
typedef struct {char name[10];unsigned last;uint16_t hits[24];} Peer;
static Peer sources[64],neighbors[24];
static Bucket *bucket_at(unsigned h){
    Bucket *b=hours+h%24;
    if(b->hour!=h){
        *b=(Bucket){.hour=h};
        for(int i=0;i<64;i++)sources[i].hits[h%24]=0;
        for(int i=0;i<24;i++)neighbors[i].hits[h%24]=0;
    }
    return b;
}
static Bucket *bucket(void){return bucket_at(now()/3600);}
static void count_peer(Peer *pool,int count,const char *s,unsigned h){
    Peer *v=pool;
    for(int i=0;i<count;i++){
        if(!strcmp(pool[i].name,s)){v=pool+i;break;}
        if(pool[i].last<v->last)v=pool+i;
    }
    if(strcmp(v->name,s)){memset(v,0,sizeof *v);strcpy(v->name,s);}
    v->last=now()+1;
    if(v->hits[h%24]<65535)v->hits[h%24]++;
}
#include "motion.h"
typedef struct {char call[10],sym[3];unsigned at;double lat,lon;} DirectFix;
static DirectFix fixes[64];
static void direct_fix(const char *src,const char *sym,double lat,double lon,unsigned t){
    DirectFix *v=fixes;
    for(unsigned i=0;i<64;i++){
        if(!strcmp(fixes[i].call,src)){v=fixes+i;break;}
        if(!fixes[i].call[0]||(v->call[0]&&fixes[i].at<v->at))v=fixes+i;
    }
    strcpy(v->call,src);strcpy(v->sym,sym);
    v->lat=lat;v->lon=lon;v->at=t;
}
static void measure(Bucket *b,const char *src,double lat,double lon){
    if(!cfg.loc)return;
    const double rad=0.017453292519943295;
    double a=cfg.lat*rad,z=lat*rad,x=(lon-cfg.lon)*rad;
    double u=sin((z-a)/2),v=sin(x/2);
    double h=u*u+cos(a)*cos(z)*v*v;
    unsigned m=(unsigned)lround(12742000*asin(sqrt(fmin(1,h))));
    double angle=atan2(sin(x)*cos(z),cos(a)*sin(z)-sin(a)*cos(z)*cos(x))/rad;
    unsigned index=(unsigned)(angle+365)/10%36;
    if(m>b->sector[index])b->sector[index]=m;
    if(m>b->distance||!b->far[0]){
        b->distance=m;strcpy(b->far,src);b->azimuth=(unsigned)lround(angle+360)%360;
    }
}
// Independent of APRS-IS policy. No changes to IGate forwarding or DIGI decisions.
static void observe_rf(const uint8_t *p,size_t n){
    Route r;
    size_t pos=route_read(&r,p,n);
    if(!pos||n-pos-2>256||!strcmp(r.src,cfg.call)||p[pos+2]=='}')return;
    for(unsigned i=0;i<r.count;i++){
        const uint8_t *a=r.path+7*i;
        if(ax_equal(a,"TCPIP")||ax_equal(a,"TCPXX"))return;
    }
    char info[257],dst[10],sym[3];
    size_t len=n-pos-2;
    if(memchr(p+pos+2,0,len))return;
    memcpy(info,p+pos+2,len);info[len]=0;
    call_text(dst,p+1);
    double lat=0,lon=0;
    Motion motion;
    bool fix=!r.used&&report_fix(dst,info,&lat,&lon,sym,&motion)
             &&isfinite(lat)&&isfinite(lon)&&(lat!=0||lon!=0);
    unsigned key=digi_key(p,pos,n);
    typedef struct {unsigned key,ts;bool valid,direct;} Observation;
    static Observation seen_rf[96];
    static unsigned cursor_rf;
    xSemaphoreTake(lock,portMAX_DELAY);
    unsigned t=now();
    Bucket *b=bucket_at(t/3600);
    char name[10]={0};
    if(r.used){
        call_text(name,r.path+7*(r.used-1));
        count_peer(neighbors,24,name,b->hour);
    }
    Observation *seen=NULL;
    for(unsigned i=0;i<96;i++){
        Observation *v=seen_rf+i;
        if(v->valid&&v->key==key&&t-v->ts<30){seen=v;break;}
    }
    if(seen){
        b->dup++;lifetime.dup++;
        if(r.used||seen->direct)log15(t,key,r.src,'X',name,NULL,0,0);
        if(r.used||seen->direct){xSemaphoreGive(lock);return;}
        // Direct copy arrived second. Keep exactly one RX, in the hour of direct reception.
        Bucket *prior=hours+(seen->ts/3600)%24;
        if(prior->hour==seen->ts/3600&&prior->rx>prior->direct)prior->rx--;
        seen->direct=true;
    }else{
        seen_rf[cursor_rf++%96]=(Observation){key,t,true,!r.used};
    }
    if(!seen)lifetime.rx++;
    log15(t,key,r.src,r.used?'R':seen?'U':'D',name,fix?sym:NULL,lat,lon);
    b->rx++;
    if(!r.used){
        b->direct++;lifetime.direct++;
        if(fix){
            b->positions++;lifetime.positions++;
            measure(&lifetime,r.src,lat,lon);
            direct_fix(r.src,sym,lat,lon,t);
            measure(b,r.src,lat,lon);
        }
    }
    xSemaphoreGive(lock);
}
static void cover_tx(Route r){
    xSemaphoreTake(lock,portMAX_DELAY);
    Bucket *b=bucket();b->tx++;r.at=now();
    lifetime.tx++;log15(r.at,0,r.src,'T',NULL,NULL,0,0);
    routes[routed++%100]=r;
    count_peer(sources,64,r.src,b->hour);
    xSemaphoreGive(lock);
}
static void path_text(const Route *r,bool after,char *out){
    out[0]=0;
    for(unsigned i=0;i<r->count;i++){
        char name[10];call_text(name,r->path+i*7);
        if(i)strcat(out,",");
        if(after&&i==r->used){
            strcat(out,cfg.call);strcat(out,"*");
            if(!strcmp(name,"WIDE2-2"))strcat(out,",WIDE2-1");
        }else{
            strcat(out,name);
            if(!after&&i+1==r->used)strcat(out,"*");
        }
    }
}
// Stream small chunks, never hold the RX mutex across HTTP writes.
static esp_err_t coverage_json(httpd_req_t *req){
    httpd_resp_set_type(req,"application/json");
    char line[448];
#define EMIT(...) do{int len=snprintf(line,sizeof line,__VA_ARGS__);if(len<0||len>=sizeof line||httpd_resp_send_chunk(req,line,len)!=ESP_OK)return ESP_FAIL;}while(0)
    xSemaphoreTake(lock,portMAX_DELAY);
    unsigned h=bucket()->hour,head_tx=routed;
    Bucket life=lifetime;
    xSemaphoreGive(lock);
    EMIT("{\"hour\":%u,\"bins\":[",h);
    for(unsigned i=0;i<24&&i<=h;i++){
        xSemaphoreTake(lock,portMAX_DELAY);
        Bucket b=hours[(h-i)%24];
        xSemaphoreGive(lock);
        if(b.hour!=h-i)b=(Bucket){0};
        EMIT("%s[%u,%u,%u,%u,\"%s\",%u",i?",":"",b.rx,b.direct,b.tx,b.dup,b.far,(unsigned)b.distance);
        int n=0;
        for(int j=0;j<36;j++)n+=sprintf(line+n,",%u",(unsigned)b.sector[j]);
        n+=sprintf(line+n,",%u,%u]",b.positions,b.azimuth);
        if(httpd_resp_send_chunk(req,line,n)!=ESP_OK)return ESP_FAIL;
    }
    for(int k=0;k<2;k++){
        EMIT("],\"%s\":[",k?"neighbors":"sources");
        int printed=0;
        for(int i=0;i<(k?24:64);i++){
            xSemaphoreTake(lock,portMAX_DELAY);
            Peer p=k?neighbors[i]:sources[i];
            unsigned hits[24]={0};
            for(unsigned j=0;j<24&&j<=h;j++)
                if(hours[(h-j)%24].hour==h-j)hits[j]=p.hits[(h-j)%24];
            xSemaphoreGive(lock);
            if(!p.name[0])continue;
            int n=sprintf(line,"%s[\"%s\"",printed++?",":"",p.name);
            for(unsigned j=0;j<24;j++)n+=sprintf(line+n,",%u",hits[j]);
            line[n++]=']';
            if(httpd_resp_send_chunk(req,line,n)!=ESP_OK)return ESP_FAIL;
        }
    }
    EMIT("],\"paths\":[");
    for(unsigned i=0;i<head_tx&&i<100;i++){
        xSemaphoreTake(lock,portMAX_DELAY);
        Route r=routes[(head_tx-1-i)%100];
        xSemaphoreGive(lock);
        char a[112],b[112];path_text(&r,false,a);path_text(&r,true,b);
        EMIT("%s[%u,\"%s\",\"%s\",\"%s\"]",i?",":"",r.at,r.src,a,b);
    }
    EMIT("],\"directFixes\":[");
    unsigned printed_fixes=0;
    for(unsigned i=0;i<64;i++){
        xSemaphoreTake(lock,portMAX_DELAY);
        DirectFix f=fixes[i];
        xSemaphoreGive(lock);
        if(!f.call[0]||f.at/3600>h||h-f.at/3600>=24)continue;
        // Symbol bytes may be quotes or backslashes.
        EMIT("%s[\"%s\",%u,%.6f,%.6f,%d,%d]",printed_fixes++?",":"",f.call,f.at,f.lat,f.lon,f.sym[0],f.sym[1]);
    }
    EMIT("],\"life\":[%u,%u,%u,%u,\"%s\",%u",life.rx,life.direct,life.tx,life.dup,life.far,life.distance);
    int end=0;
    for(int i=0;i<36;i++)end+=sprintf(line+end,",%u",life.sector[i]);
    end+=sprintf(line+end,",%u,%u]}",life.positions,life.azimuth);
    if(httpd_resp_send_chunk(req,line,end)!=ESP_OK)return ESP_FAIL;
#undef EMIT
    return httpd_resp_send_chunk(req,NULL,0);
}
