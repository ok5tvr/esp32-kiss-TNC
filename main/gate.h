#pragma once
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
typedef struct {char line[512];unsigned hash,at,trace;bool local19;} Frame;
static bool address(const char *s){
    size_t n=strspn(s,"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");
    if(!n||n>6)return false;
    s+=n;
    if(!*s)return true;
    if(*s++!='-'||!*s||strlen(s)>2||strspn(s,"0123456789")!=strlen(s))return false;
    return atoi(s)<=15;
}
static bool convert(Frame *f,const uint8_t *p,size_t n,const char *gate){
    if(n<18||p[0]||!address(gate))return false;
    char a[10][12]={0};
    unsigned i=1,count=0,last=0;
    for(;;){
        if(count==10||i+7>n)return false;
        char *s=a[count];
        for(int j=0;j<6;j++){
            if(p[i+j]&1)return false;
            s[j]=p[i+j]>>1;
            if(!s[j])return false;
        }
        int end=6;
        while(end&&s[end-1]==' ')s[--end]=0;
        if(!end||strspn(s,"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")!=(size_t)end)return false;
        if(!strcmp(s,"NOGATE")||!strcmp(s,"RFONLY")||!strcmp(s,"TCPIP")||
           !strcmp(s,"TCPXX")||!strcmp(s,"NOCALL"))return false;
        uint8_t b=p[i+6];
        unsigned ssid=(b>>1)&15;
        if(ssid)snprintf(s+end,6,"-%u",ssid);
        if(count>=2&&(b&128))last=count;
        count++;i+=7;
        if(b&1)break;
    }
    if(count<2||i+2>=n||p[i]!=3||p[i+1]!=240)return false;
    i+=2;
    if(n-i>256||p[i]=='}'||p[i]=='?'||memchr(p+i,0,n-i)||
       memchr(p+i,10,n-i)||memchr(p+i,13,n-i))return false;
    int pos=sprintf(f->line,"%s>%s",a[1],a[0]);
    unsigned h=2166136261u;
    for(int j=0;j<pos;j++)h=(h^(uint8_t)f->line[j])*16777619u;
    for(unsigned j=i;j<n;j++)h=(h^p[j])*16777619u;
    f->hash=h;
    for(unsigned j=2;j<count;j++)pos+=sprintf(f->line+pos,",%s%s",a[j],last==j?"*":"");
    pos+=sprintf(f->line+pos,",qAO,%s:",gate);
    memcpy(f->line+pos,p+i,n-i);
    strcpy(f->line+pos+n-i,"\r\n");
    return true;
}
static bool verified(const char *line,const char *call){
    char prefix[60];
    snprintf(prefix,sizeof prefix,"# logresp %s verified",call);
    size_t n=strlen(prefix);
    return !strncmp(line,prefix,n)&&(!line[n]||line[n]==','||line[n]==' ');
}
