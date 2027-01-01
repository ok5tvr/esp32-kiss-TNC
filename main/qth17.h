#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
// Fusion extension, after KISS unescaping: 06 R magnitude length(lo7,hi7) AX.25
static inline int unpack17(uint8_t **data,size_t *len){
    uint8_t *p=*data;
    if(*len<22||*len>333||p[0]!=6||p[1]!='R'||!p[2]||p[2]>160||
       p[3]>127||p[4]>2||*len!=5u+p[3]+128u*p[4])return 0;
    int dbm=-(int)p[2];
    *data=p+4;*len-=4;p[4]=0;return dbm;
}
typedef struct {unsigned key,at;uint8_t hop;bool valid;} Trace17;
static inline bool echo17(Trace17 *t,unsigned key,unsigned ts,unsigned hop){
    if(!t->valid||ts-t->at>=30||key!=t->key||hop!=t->hop)return false;
    t->valid=false;return true;
}
// Count actual samples, excluding time before boot. Current hour plus previous slots.
typedef struct {unsigned hour;uint16_t count,up[4];} Hour17;
static inline void tick17(Hour17 *hours,unsigned t,unsigned state){
    unsigned h=t/3600;
    Hour17 *b=hours+h%168;
    if(b->hour!=h)*b=(Hour17){.hour=h};
    b->count++;
    for(int i=0;i<4;i++)b->up[i]+=(state>>i)&1;
}
static inline void summary17(const Hour17 *hours,unsigned t,unsigned span,unsigned *v){
    memset(v,0,5*sizeof *v);
    for(unsigned i=0;i<168;i++)if(t/3600-hours[i].hour<span){
        v[0]+=hours[i].count;
        for(int k=0;k<4;k++)v[k+1]+=hours[i].up[k];
    }
}
