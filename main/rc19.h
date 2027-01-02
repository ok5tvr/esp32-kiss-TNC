#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
enum {R_STATUS,R_STATS,R_TEMP,R_UPTIME,R_DX,R_HEARD,R_GPS,R_VER,R_HELP,
      R_DOFF,R_DON,R_IOFF,R_ION,R_DOWN,R_FILL,R_WIDE,R_BEACON,R_TELE,R_USB,R_BOOT,R_COUNT};
static const char *const names19[R_COUNT]={"STATUS","STATS","TEMP","UPTIME","DX","HEARD","GPS","VER","HELP",
    "DIGI OFF","DIGI ON","IGATE OFF","IGATE ON","DOWN OFF","MODE FILL","MODE WIDE","BEACON","TELEMETRY","USBRESET","REBOOT"};
typedef struct {char src[10],text[32],msgid[6];unsigned at,trace;bool is;} Input19;
typedef struct {Input19 req;unsigned idx,until,wrong;} Pending19;
static inline bool digits19(const char *s,size_t n){
    return strlen(s)==n&&strspn(s,"0123456789")==n;
}
static inline int command19(const char *s,unsigned *mins){
    *mins=30;
    for(int i=0;i<R_COUNT;i++){
        size_t n=strlen(names19[i]);
        if(!strcmp(s,names19[i]))return i;
        if((i==R_DOFF||i==R_IOFF||i==R_DOWN)&&!strncmp(s,names19[i],n)&&s[n]==' '){
            const char *p=s+n+1;
            if(!*p||strlen(p)>3||!digits19(p,strlen(p)))return -1;
            *mins=atoi(p);return *mins>=1&&*mins<=180?i:-1;
        }
    }
    return -1;
}
static inline bool auth19(const Pending19 *p,const Input19 *a,unsigned t){
    if(!p->idx||t>=p->until||p->req.is!=a->is||strcmp(p->req.src,a->src))return false;
    char prefix[20];snprintf(prefix,sizeof prefix,"AUTH %02u ",p->idx);
    size_t n=strlen(prefix);
    return !strncmp(a->text,prefix,n)&&digits19(a->text+n,8);
}
// Strip only a standard trailing APRS message number. Never accept truncated text.
static inline bool text19(const char *s,char out[32]){
    while(*s==' ')s++;
    size_t n=strcspn(s,"{");
    if(s[n]){
        const char *id=s+n+1;
        const char *chars="0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
        size_t k=strspn(id,chars);
        if(id[k]=='}'){
            if(k!=2||!(strlen(id+k+1)==0||strlen(id+k+1)==2)||strspn(id+k+1,chars)!=strlen(id+k+1))return false;
        }else if(!k||k>5||id[k])return false;
    }
    while(n&&s[n-1]==' ')n--;
    if(!n||n>=32)return false;
    for(size_t i=0;i<n;i++){
        char c=s[i];out[i]=c>='a'&&c<='z'?c-32:c;
    }
    out[n]=0;return true;
}
