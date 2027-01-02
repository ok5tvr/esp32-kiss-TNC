#include <strings.h>
#include "rc19.h"
#include "rc_trace.h"
static atomic_uint digi_until19,igate_until19,down_until19,mode19;
static atomic_bool enabled19;
static QueueHandle_t inbox19;
static bool igate19(void){return cfg.enabled&&now()>=igate_until19;}
static bool down19(void){return igate19()&&cfg.down&&now()>=down_until19;}
static bool digi19(void){return now()>=digi_until19&&(cfg.w1||cfg.wide||cfg.w2||cfg.direct);}
// Match only a complete read-only query. Never pass normalized input to AUTH or actions.
static int query23(const char *s,const char **error){
    const char *spaces=" \t";
    const char *chars="0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
    s+=strspn(s,spaces);
    if(*s=='?'){s++;s+=strspn(s,spaces);}
    for(int q=0;q<R_DOFF;q++){
        size_t n=strlen(names19[q]);
        if(strncasecmp(s,names19[q],n))continue;
        const char *p=s+n;
        p+=strspn(p,spaces);
        if(*p=='?'){p++;p+=strspn(p,spaces);}
        if(*p=='{'){
            size_t k=strspn(++p,chars);
            if(!k||k>5){*error="ID";return q;}
            p+=k;
            if(*p=='}'){
                k=strspn(++p,chars);
                if(k>5){*error="ACK";return q;}
                p+=k;
            }
        }
        p+=strspn(p," \t\r\n");
        if(*p)*error=(unsigned char)*p<32||(unsigned char)*p>=127?"BINARY":"EXTRA";
        return q;
    }
    return -1;
}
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
    const char *error=NULL;
    int q=query23(body,&error);
    bool parsed;
    if(q>=0){
        strcpy(a.text,names19[q]);
        parsed=!error;
    }else parsed=text19(body,a.text);
    unsigned mins;
    bool known=parsed&&(auth||command19(a.text,&mins)>=0);
    if(!known&&!auth&&q<0)return false;
    const char *number=strchr(body,'{');
    if(known&&number){
        number++;
        size_t len=strspn(number,"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ");
        if(len&&len<=5)memcpy(a.msgid,number,len);
    }
    received22(&a,dest,q>=0||known?a.text:"AUTH");
    if(strcmp(dest,cfg.call)){state22(a.trace,"SSID",NULL);return false;}
    if(!known){state22(a.trace,error?error:"FORMAT",NULL);return auth;}
    if(!enabled19){state22(a.trace,cfg.tx?"OFF":"TX OFF",NULL);return auth;}
    if(!strcmp(src,cfg.call))state22(a.trace,"SELF",NULL);
    else if(updating||paused)state22(a.trace,paused?"STOP":"OTA",NULL);
    else if(!inbox19||xQueueSend(inbox19,&a,0)!=pdTRUE)state22(a.trace,"FULL",NULL);
    return true;
}
static bool rf19(const uint8_t *p,size_t n){
    Route r;
    size_t i=route_read(&r,p,n);
    if(!i||n-i-2>256||p[i+2]!=':')return false;
    size_t end=n;
    while(end>i+2&&!p[end-1])end--;
    if(memchr(p+i+2,0,end-i-2))return false;
    for(unsigned k=0;k<r.count;k++)
        if(ax_equal(r.path+7*k,"TCPIP")||ax_equal(r.path+7*k,"TCPXX"))return false;
    char info[257]={0};memcpy(info,p+i+2,end-i-2);
    if(end!=n){
        const char *error=NULL;
        if(end-i-2<12||query23(info+11,&error)<0)return false;
    }
    return take19(r.src,info,false);
}
