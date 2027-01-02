#include <strings.h>
#include "rc19.h"
#include "rc_trace.h"
static atomic_uint digi_until19,igate_until19,down_until19,mode19;
static atomic_bool enabled19;
static QueueHandle_t inbox19;
static bool igate19(void){return cfg.enabled&&now()>=igate_until19;}
static bool down19(void){return igate19()&&cfg.down&&now()>=down_until19;}
static bool digi19(void){return now()>=digi_until19&&(cfg.w1||cfg.wide||cfg.w2||cfg.direct);}
static bool take19(const char *src,const char *info,bool is){
    char dest[10];
    if(!target(info,dest)||!cfg.call[0])return false;
    size_t base=strcspn(cfg.call,"-");
    if(strcspn(dest,"-")!=base||strncmp(dest,cfg.call,base))return false;
    Input19 a={.is=is,.at=now()};
    strcpy(a.src,src);
    const char *body=info+11;
    while(*body==' ')body++;
    bool auth=!strncasecmp(body,"AUTH ",5);
    bool parsed=text19(body,a.text);
    unsigned mins;
    bool known=parsed&&(auth||command19(a.text,&mins)>=0);
    if(!known&&!auth&&strncasecmp(body,"DX",2))return false;
    received22(&a,dest,known?a.text:auth?"AUTH":"DX ?");
    if(strcmp(dest,cfg.call)){state22(a.trace,"SSID",NULL);return false;}
    if(!known){state22(a.trace,"FORMAT",NULL);return auth;}
    if(!enabled19){state22(a.trace,cfg.tx?"OFF":"TX OFF",NULL);return auth;}
    if(!strcmp(src,cfg.call))state22(a.trace,"SELF",NULL);
    else if(updating||paused)state22(a.trace,paused?"STOP":"OTA",NULL);
    else if(!inbox19||xQueueSend(inbox19,&a,0)!=pdTRUE)state22(a.trace,"FULL",NULL);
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
