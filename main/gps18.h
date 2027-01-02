#pragma once
#include <math.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
typedef struct {double lat,lon,speed,course;unsigned stamp,utc;} Fix18;
static inline bool decimal18(const char *s,double *v){
    if(!*s||strspn(s,"0123456789.")!=strlen(s))return false;
    char *end;
    *v=strtod(s,&end);
    return !*end&&isfinite(*v);
}
static inline bool degrees18(char *s,char *h,const char *pair,double *out){
    double x;
    if(strlen(h)!=1||!strchr(pair,*h)||!decimal18(s,&x)||x>18000||
       strcspn(s,".")!=(pair[0]=='N'?4:5))return false;
    double d=floor(x/100),m=x-100*d;
    *out=(d+m/60)*(*h==pair[0]?1:-1);
    return m<60&&fabs(*out)<=(pair[0]=='N'?90:180);
}
static inline unsigned fields18(char *s,char **a){
    char *end=strchr(s,'*');
    if(*s!='$'||!end||strlen(end)!=3||strspn(end+1,"0123456789abcdefABCDEF")!=2)return false;
    unsigned sum=0;
    for(char *p=s+1;p<end;p++)sum^=(unsigned char)*p;
    if(sum!=strtoul(end+1,NULL,16))return false;
    *end=0;
    a[0]=s;
    unsigned n=1;
    for(char *p=s;*p&&n<15;p++)if(*p==','){*p=0;a[n++]=p+1;}
    return strlen(s)==6?n:0;
}
typedef struct {unsigned stamp,utc;int sats;double altitude;} Gga18;
static inline bool gga18(char *s,unsigned t,Gga18 *g){
    char *a[15];
    unsigned n=fields18(s,a);
    if(!n||strcmp(s+3,"GGA"))return false;
    double utc;
    if(n<11||!decimal18(a[1],&utc)||strcspn(a[1],".")!=6||utc>=240000||
       (int)utc%100>=60||(int)utc/100%100>=60){
        g->stamp=0;return true;
    }
    unsigned sec=(unsigned)utc+1;
    if(sec==g->utc)return false;
    *g=(Gga18){.stamp=t+1,.utc=sec,.sats=-1,.altitude=NAN};
    if(*a[7]&&strlen(a[7])<=2&&strspn(a[7],"0123456789")==strlen(a[7]))g->sats=atoi(a[7]);
    double alt;
    bool neg=*a[9]=='-';
    if(strlen(a[6])==1&&strchr("12345",*a[6])&&!strcmp(a[10],"M")&&
       decimal18(a[9]+neg,&alt)&&alt<100000)g->altitude=neg?-alt:alt;
    return true;
}
static inline bool recent_gga18(Gga18 g,unsigned t){return g.stamp&&t+1-g.stamp<6;}
// Accept only checksum-verified RMC. Repeated UTC cannot keep a stale fix alive.
static inline bool rmc18(char *s,unsigned t,Fix18 *f){
    char *a[15];
    unsigned n=fields18(s,a);
    if(!n||strcmp(s+3,"RMC"))return false;
    Fix18 v={.course=-1};
    double utc;
    if(n<10||strcmp(a[2],"A")||(n>12&&!strcmp(a[12],"N"))||
        !decimal18(a[1],&utc)||strcspn(a[1],".")!=6||utc>=240000||
        (int)utc%100>=60||(int)utc/100%100>=60||
        !degrees18(a[3],a[4],"NS",&v.lat)||!degrees18(a[5],a[6],"EW",&v.lon)||
        (!v.lat&&!v.lon)||!decimal18(a[7],&v.speed)||v.speed>999||
        (*a[8]&&(!decimal18(a[8],&v.course)||v.course>360))){
        f->stamp=0;return true;
    }
    v.utc=(unsigned)utc+1;
    if(v.utc==f->utc)return false;
    v.speed*=1.852;v.stamp=t+1;*f=v;return true;
}
static inline bool fresh18(Fix18 f,unsigned t){return f.stamp&&t+1-f.stamp<6;}
static inline bool smart18(Fix18 f,double last,unsigned age){
    if(f.speed<5)return age>=1800;
    double delta=fabs(f.course-last);
    return age>=fmax(60,5400/f.speed)||
        (age>=30&&last>=0&&f.course>=0&&fmin(delta,360-delta)>=25+400/f.speed);
}
