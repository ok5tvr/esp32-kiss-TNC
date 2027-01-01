#include "main/link.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    uint8_t diag[]={6,'D',' ','1',' ','2',' ','3',' ','4'};
    assert(soft_reply(diag,sizeof diag)&&!soft_reply(diag,sizeof diag-1));
    diag[5]='X';assert(!soft_reply(diag,sizeof diag));
    Link l={.mode=MINI_CABLE,.baud=115200};
    assert(valid_link(&l));
    l.kport=2;assert(!valid_link(&l));
    l.mode=SERIAL_KISS;assert(valid_link(&l));
    l.mode=MINI_BLE;l.kport=0;strcpy(l.peer,"00:01:02:AA:BB:FF");
    assert(valid_link(&l));l.peer[0]='G';assert(!valid_link(&l));
    for(unsigned port=0;port<16;port++){
        uint8_t buf[8]={192,0,123,192};unsigned len=4;
        assert(set_port(buf,&len,sizeof buf,port));
        assert(buf[len-1]==192&&buf[len-2]==123);
        if(port==12)assert(len==5&&buf[1]==219&&buf[2]==220);
        else assert(len==4&&buf[1]==port*16);
    }
    bool wait=true;
    uint8_t frame[18]={0},end[]={6,69,78,68};
    assert(!live_packet(frame,sizeof frame,0,&wait)&&wait);
    assert(!live_packet(end,sizeof end,0,&wait)&&!wait);
    assert(live_packet(frame,sizeof frame,0,&wait));
    frame[0]=0xc0;assert(!live_packet(frame,18,0,&wait));
    assert(live_packet(frame,18,12,&wait)&&!frame[0]);
    puts("PASS: transport profiles, 16 KISS ports, BLE cache barrier");
}
