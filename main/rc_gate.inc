#include "rc19.h"
static atomic_uint digi_until19,igate_until19,down_until19,mode19;
static atomic_bool enabled19;
static QueueHandle_t inbox19;
static bool igate19(void){return cfg.enabled&&now()>=igate_until19;}
static bool down19(void){return igate19()&&cfg.down&&now()>=down_until19;}
static bool digi19(void){return now()>=digi_until19&&(cfg.w1||cfg.wide||cfg.w2||cfg.direct);}
static bool take19(const char *src,const char *info,bool is){
    char dest[10];
    if(!target(info,dest)||strcmp(dest,cfg.call))return false;
    Input19 a={.is=is,.at=now()};
    const char *body=info+11;
    bool auth=!strncasecmp(body,"AUTH ",5);
    if(!enabled19||!text19(body,a.text))return auth;
    unsigned mins;
    if(!auth&&command19(a.text,&mins)<0)return false;
    if(strcmp(src,cfg.call)&&inbox19&&!updating&&!paused){
        strcpy(a.src,src);xQueueSend(inbox19,&a,0);
    }
    return true;
}
static bool rf19(const uint8_t *p,size_t n){
    Route r;
    size_t i=route_read(&r,p,n);
    if(!i||n-i-2>256||p[i+2]!=':'||memchr(p+i+2,0,n-i-2))return false;
    for(unsigned k=0;k<r.count;k++)
        if(ax_equal(r.path+7*k,"TCPIP")||ax_equal(r.path+7*k,"TCPXX"))return false;
    char info[257]={0};memcpy(info,p+i+2,n-i-2);
    return take19(r.src,info,false);
}
