#pragma once
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

static unsigned byte_value(unsigned x){return x>255?255:x;}
static void tele_data(char out[96],unsigned seq,const unsigned values[5],const bool states[8]){
    char bits[9]={0};
    for(int i=0;i<8;i++)bits[i]=states[i]?'1':'0';
    snprintf(out,96,"T#%03u,%03u,%03u,%03u,%03u,%03u,%s",seq%1000,
        byte_value(values[0]),byte_value(values[1]),byte_value(values[2]),
        byte_value(values[3]),byte_value(values[4]),bits);
}
static void tele_definition(char out[96],const char *call,unsigned i){
    static const char *const meta[]={
        "PARM.RX,TX,IS,Heap,WiFi,USB,WLAN,IS,TX,W1,W2,Gate,BC",
        "UNIT.pkt,pkt,pkt,KiB,dBm,on,on,on,on,on,on,on,on",
        "EQNS.0,1,0,0,1,0,0,1,0,0,1,0,0,-1,0",
        "BITS.11111111,OK5TVR iGate"
    };
    snprintf(out,96,":%-9.9s:%s",call,meta[i%4]);
}
