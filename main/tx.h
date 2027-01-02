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
// Bits 0 and 1 select WIDE1-1 and WIDE2-1 in that order.
static bool originate_path(Tx *t,const char *call,const char *info,unsigned path){
    uint8_t p[286];
    if(path>3)return false;
    if(!address(call)||!info[0]||strlen(info)>256||strpbrk(info,"\r\n"))return false;
    put_addr(p,"APRS",128);put_addr(p+7,call,!path);
    size_t i=14;
    if(path&1){put_addr(p+i,"WIDE1-1",!(path&2));i+=7;}
    if(path&2){put_addr(p+i,"WIDE2-1",1);i+=7;}
    p[i++]=3;p[i++]=240;
    memcpy(p+i,info,strlen(info));return encode(t,p,i+strlen(info));
}
static bool originate(Tx *t,const char *call,const char *info){
    return originate_path(t,call,info,0);
}
#include "digi.h"
static bool position(const char *s,double *lat,double *lon){
    if(!*s)return false;
    int offset=(*s=='!'||*s=='=')?1:(*s=='/'||*s=='@')?8:0;
    if(!offset||strlen(s)<offset+19)return false;
    s+=offset;
    for(int i=0;i<18;i++)if(i!=4&&i!=7&&i!=8&&i!=14&&i!=17&&(s[i]<'0'||s[i]>'9'))return false;
    if(s[4]!='.'||s[14]!='.'||!strchr("NS",s[7])||!strchr("EW",s[17]))return false;
    // Bound minutes so E followed by a digit cannot become an exponent.
    char minutes[6]={0};
    memcpy(minutes,s+2,5);double m=atof(minutes);
    memcpy(minutes,s+12,5);double l=atof(minutes);
    *lat=(atoi(s)/100+m/60)*(s[7]=='S'?-1:1);
    *lon=(atoi(s+9)/100+l/60)*(s[17]=='W'?-1:1);
    return m<60&&l<60&&fabs(*lat)<=90&&fabs(*lon)<=180;
}
static void coord(char *s,double x,bool lon){
    int u=(int)(fabs(x)*6000+0.5);
    sprintf(s,"%0*d%02d.%02d%c",lon?3:2,u/6000,u/100%60,u%100,lon?(x<0?'W':'E'):(x<0?'S':'N'));
}

static inline bool aprs_symbol(char *s){
    if(strlen(s)!=2||s[1]<33||s[1]>126)return false;
    if(s[0]>='a'&&s[0]<='z')s[0]-='a'-'A';
    return strchr("/\\0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ",s[0])!=NULL;
}
static inline void beacon_info(char *out,size_t cap,double lat,double lon,const char *sym,const char *comment){
    char a[24],b[24];
    coord(a,lat,false);coord(b,lon,true);
    snprintf(out,cap,"!%s%c%s%c%s",a,sym[0],b,sym[1],comment);
}

// Station reports only: objects/items must not move their owner.
static inline bool station_fix(const char *info,double *lat,double *lon,char sym[3]){
    if(!*info||!strchr("!=/@",*info))return false;
    size_t off=strchr("/@",*info)?8:1;
    if(strlen(info)<off+13)return false;
    const char *s=info+off;
    double a,b;
    char code[3]={0};
    if(position(info,&a,&b)){
        code[0]=s[8];code[1]=s[18];
    }else{
        // Compressed APRS uses a..j for numeric overlays.
        if(!strchr("/\\ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghij",s[0]))return false;
        code[0]=(s[0]>='a')?'0'+s[0]-'a':s[0];code[1]=s[9];
        unsigned y=0,x=0;
        for(int i=1;i<=8;i++){
            if(s[i]<33||s[i]>123)return false;
            if(i<=4)y=y*91+s[i]-33;
            else x=x*91+s[i]-33;
        }
        a=90-y/380926.0;b=x/190463.0-180;
        if(fabs(a)>90||fabs(b)>180)return false;
    }
    if(!aprs_symbol(code))return false;
    *lat=a;*lon=b;memcpy(sym,code,3);return true;
}
