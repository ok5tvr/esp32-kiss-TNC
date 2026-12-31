// Fixed RAM footprint. Each bucket covers one hour from boot.
typedef struct {
    unsigned hour,rx,direct,tx,dup;
    uint16_t sector[36],distance;
    char far[10];
} Bucket;
static Bucket hours[24];
static Route routes[100];
static unsigned routed;
typedef struct {char name[10];unsigned last;uint16_t hits[24];} Peer;
static Peer sources[64],neighbors[24];
static Bucket *bucket(void){
    unsigned h=now()/3600;
    Bucket *b=hours+h%24;
    if(b->hour!=h){
        *b=(Bucket){.hour=h};
        for(int i=0;i<64;i++)sources[i].hits[h%24]=0;
        for(int i=0;i<24;i++)neighbors[i].hits[h%24]=0;
    }
    return b;
}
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
static void cover_rx(const Route *r,bool fix,double lat,double lon){
    Bucket *b=bucket();b->rx++;
    if(r->used){
        char name[10];call_text(name,r->path+7*(r->used-1));
        count_peer(neighbors,24,name,b->hour);return;
    }
    b->direct++;
    if(!fix||!cfg.loc)return;
    const double rad=0.017453292519943295;
    double a=cfg.lat*rad,z=lat*rad,x=(lon-cfg.lon)*rad;
    double d=6371*acos(fmin(1,fmax(-1,sin(a)*sin(z)+cos(a)*cos(z)*cos(x))));
    unsigned m=(unsigned)lround(d*2);
    double angle=atan2(sin(x)*cos(z),cos(a)*sin(z)-sin(a)*cos(z)*cos(x))/rad;
    unsigned index=(unsigned)(angle+365)/10%36;
    if(m>b->sector[index])b->sector[index]=m;
    if(m>b->distance||!b->far[0]){b->distance=m;strcpy(b->far,r->src);}
}
static void cover_tx(Route r){
    xSemaphoreTake(lock,portMAX_DELAY);
    Bucket *b=bucket();b->tx++;r.at=now();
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
    char line[384];
#define EMIT(...) do{int len=snprintf(line,sizeof line,__VA_ARGS__);if(len<0||len>=sizeof line||httpd_resp_send_chunk(req,line,len)!=ESP_OK)return ESP_FAIL;}while(0)
    xSemaphoreTake(lock,portMAX_DELAY);
    unsigned h=bucket()->hour,head_tx=routed;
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
        line[n++]=']';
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
    EMIT("]}");
#undef EMIT
    return httpd_resp_send_chunk(req,NULL,0);
}
