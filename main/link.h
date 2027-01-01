#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
enum { FUSION, MINI_CABLE, MINI_BLE, SERIAL_KISS };
typedef struct {
    unsigned mode,baud,kport;
    char peer[18];
    bool reconnect;
} Link;
static inline bool valid_link(const Link *l){
    if(l->mode>SERIAL_KISS||l->kport>15)return false;
    if(l->mode!=SERIAL_KISS&&(l->kport||l->baud!=115200))return false;
    if(l->baud!=9600&&l->baud!=19200&&l->baud!=38400&&l->baud!=57600&&l->baud!=115200)return false;
    if(!l->peer[0])return true;
    if(l->peer[17])return false;
    for(int i=0;i<17;i++){
        char c=l->peer[i];
        if(!c||(i%3==2?c!=':':!strchr("0123456789ABCDEF",c)))return false;
    }
    return true;
}
// KISS port 12 produces FEND and must be escaped even in the command byte.
static inline bool set_port(uint8_t *buf,unsigned *len,unsigned cap,unsigned port){
    if(*len<3||*len>cap||buf[0]!=192||buf[1]!=0||port>15)return false;
    if(port==12){
        if(*len==cap)return false;
        memmove(buf+3,buf+2,*len-2);(*len)++;
        buf[1]=219;buf[2]=220;
    }else buf[1]=port<<4;
    return true;
}
static inline bool live_packet(uint8_t *p,size_t n,unsigned port,bool *waiting){
    if(*waiting){
        if(n==4&&!memcmp(p,"\006END",4))*waiting=false;
        return false;
    }
    if(n<17||p[0]!=(port<<4))return false;
    p[0]=0;return true;
}

// OK1CDJ SOFT TNC sends command 6 and a space-separated diagnostic line.
static inline bool soft_reply(const uint8_t *p,size_t n){
    if(n<10||p[0]!=6||p[1]!='D'||p[2]!=' ')return false;
    unsigned fields=0;
    for(size_t i=3;i<n;i++){
        if(p[i]==' ')continue;
        if(p[i]<'0'||p[i]>'9')return false;
        if(p[i-1]==' ')fields++;
    }
    return fields>=4;
}
