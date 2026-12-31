#pragma once
#include "gate.h"
#include <math.h>
typedef struct {uint8_t data[768]; unsigned len,at; char label[32];} Tx;
static void escape_byte(Tx *t,uint8_t b){
    if(b==192||b==219){t->data[t->len++]=219;b=b==192?220:221;}
    t->data[t->len++]=b;
}
static bool encode(Tx *t,const uint8_t *raw,size_t n){
    if(n<17||n>328)return false;
    t->len=0;t->data[t->len++]=192;t->data[t->len++]=0;
    for(size_t i=0;i<n;i++)escape_byte(t,raw[i]);
    t->data[t->len++]=192;return true;
}
static void put_addr(uint8_t *p,const char *s,unsigned flags){
    const char *dash=strchr(s,'-');
    unsigned len=dash?(unsigned)(dash-s):strlen(s);
    for(unsigned i=0;i<6;i++)p[i]=(i<len?s[i]:' ')<<1;
    p[6]=96|flags|(dash?atoi(dash+1)<<1:0);
}
static bool originate(Tx *t,const char *call,const char *info){
    uint8_t p[272];
    if(!address(call)||!info[0]||strlen(info)>256||strpbrk(info,"\r\n"))return false;
    put_addr(p,"APRS",128);put_addr(p+7,call,1);p[14]=3;p[15]=240;
    memcpy(p+16,info,strlen(info));return encode(t,p,16+strlen(info));
}
// Input is validated by convert(), includes the KISS port byte.
static bool repeat_frame(Tx *t,const uint8_t *p,size_t n,const char *call,bool w1,bool w2){
    if(n<25||n>329||(p[14]&1)||!address(call))return false;
    uint8_t raw[328],own[7],a[7];put_addr(own,call,0);
    size_t i=15,next=0;
    for(;i+7<=n;i+=7){
        if(!memcmp(p+i,own,6)&&!((p[i+6]^own[6])&30))return false;
        if(!(p[i+6]&128)&&!next)next=i;
        if(p[i+6]&1)break;
    }
    if(!next||i+7>n)return false;
    bool match=false;
    for(int k=1;k<=2;k++){
        put_addr(a,k==1?"WIDE1-1":"WIDE2-1",0);
        if((k==1?w1:w2)&&!memcmp(p+next,a,6)&&!((p[next+6]^a[6])&30))match=true;
    }
    if(!match)return false;
    memcpy(raw,p+1,n-1);put_addr(raw+next-1,call,128|(p[next+6]&1));
    return encode(t,raw,n-1);
}
static bool position(const char *s,double *lat,double *lon){
    if(!*s)return false;
    int offset=(*s=='!'||*s=='=')?1:(*s=='/'||*s=='@')?8:0;
    if(!offset||strlen(s)<offset+19)return false;
    s+=offset;
    for(int i=0;i<18;i++)if(i!=4&&i!=7&&i!=8&&i!=14&&i!=17&&(s[i]<'0'||s[i]>'9'))return false;
    if(s[4]!='.'||s[14]!='.'||!strchr("NS",s[7])||!strchr("EW",s[17]))return false;
    double m=atof(s+2),l=atof(s+12);
    *lat=(atoi(s)/100+m/60)*(s[7]=='S'?-1:1);
    *lon=(atoi(s+9)/100+l/60)*(s[17]=='W'?-1:1);
    return m<60&&l<60&&fabs(*lat)<=90&&fabs(*lon)<=180;
}
static void coord(char *s,double x,bool lon){
    int u=(int)(fabs(x)*6000+0.5);
    sprintf(s,"%0*d%02d.%02d%c",lon?3:2,u/6000,u/100%60,u%100,lon?(x<0?'W':'E'):(x<0?'S':'N'));
}
