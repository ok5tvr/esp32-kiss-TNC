#pragma once
#include "tx.h"

// APRS101 chapters 8–10. NAN means absent, including after a new fix.
typedef struct {double kmh,course,metres;bool mice,ambiguous;} Motion;

static inline int decimal_field(const char *s,int n){
    int v=0;
    for(int i=0;i<n;i++){
        if(s[i]<'0'||s[i]>'9')return -1;
        v=v*10+s[i]-'0';
    }
    return v;
}
static inline void comment_height(const char *s,Motion *m){
    const char *p=strstr(s,"/A=");
    if(!p)return;
    p+=3;
    int neg=*p=='-';
    int feet=decimal_field(p+neg,6-neg);
    if(feet>=0)m->metres=(neg?-feet:feet)*0.3048;
}
static inline bool mice_fix(const char *dst,const char *info,double *lat,double *lon,char sym[3],Motion *m){
    const unsigned char *p=(const unsigned char *)info;
    if(strcspn(info,"\r\n")<9||strlen(dst)<6)return false;
    int d[6]={0},missing=0;
    for(int i=0;i<6;i++){
        char c=dst[i];
        if(c=='L'||c=='Z'||(i<3&&c=='K')){
            if(i<2)return false;
            missing++;continue;
        }
        if(missing)return false;
        if(c>='0'&&c<='9')d[i]=c-'0';
        else if(c>='P'&&c<='Y')d[i]=c-'P';
        else if(i<3&&c>='A'&&c<='J')d[i]=c-'A';
        else return false;
    }
    for(int i=1;i<=6;i++)if(p[i]<28||p[i]>127)return false;
    int deg=p[1]-28+(dst[4]>='P'?100:0);
    if(deg>=190)deg-=190;
    else if(deg>=180)deg-=80;
    int minlon=p[2]-28;
    if(minlon>=60)minlon-=60;
    if(d[2]>=6)return false;
    int y=d[2]*1000+d[3]*100+d[4]*10+d[5],x=minlon*100+p[3]-28;
    if(missing){
        const int steps[]={1,10,100,1000,6000};
        int step=steps[missing];
        y=y/step*step+step/2;x=x/step*step+step/2;
    }
    double a=d[0]*10+d[1]+y/6000.0,b=deg+x/6000.0;
    char code[]={info[8],info[7],0};
    if(a>90||b>180||!aprs_symbol(code))return false;
    int knots=(p[4]-28)*10+(p[5]-28)/10;
    int course=(p[5]-28)%10*100+p[6]-28;
    if(knots>=800)knots-=800;
    if(course>=400)course-=400;
    m->kmh=knots*1.852;
    if(course>0&&course<=360)m->course=course;
    m->mice=true;m->ambiguous=missing!=0;
    const char *tail=info+9;
    // Some radios prefix the status with a device identifier.
    if(strlen(tail)>=5&&tail[4]=='}'&&strchr(" >]\x60'",*tail))tail++;
    if(strlen(tail)>=4&&tail[3]=='}'){
        int value=0;
        for(int i=0;i<3;i++){
            if(tail[i]<33||tail[i]>123){value=-1;break;}
            value=value*91+tail[i]-33;
        }
        if(value>=0)m->metres=value-10000;
    }
    if(isnan(m->metres))comment_height(tail,m);
    *lat=dst[3]>='P'?a:-a;*lon=dst[5]>='P'?-b:b;
    memcpy(sym,code,3);return true;
}
static inline bool report_fix(const char *dst,const char *info,double *lat,double *lon,char sym[3],Motion *out){
    Motion m={.kmh=NAN,.course=NAN,.metres=NAN};
    if(*info=='\x60'||*info=='\''){
        if(!mice_fix(dst,info,lat,lon,sym,&m))return false;
    }else{
        if(!station_fix(info,lat,lon,sym))return false;
        const char *s=info+(strchr("/@",*info)?8:1);
        bool wx=sym[1]=='_';
        if(*s>='0'&&*s<='9'){
            s+=19;
            if(!wx&&strlen(s)>=7&&s[3]=='/'){
                int c=decimal_field(s,3),v=decimal_field(s+4,3);
                if(c>0&&c<=360)m.course=c;
                if(v>=0&&(c>=0||!strncmp(s,".../",4)||!strncmp(s,"   /",4)))m.kmh=v*1.852;
            }
        }else{
            int c=s[10]-33,v=s[11]-33,t=s[12]-33;
            if(c>=0&&c<=90&&v>=0&&v<=90&&t>=0&&t<=63){
                if((t&24)==16)m.metres=pow(1.002,c*91+v)*0.3048;
                else if(c<90&&!wx){m.course=c*4;m.kmh=(pow(1.08,v)-1)*1.852;}
            }
            s+=13;
        }
        comment_height(s,&m);
    }
    *out=m;return true;
}
