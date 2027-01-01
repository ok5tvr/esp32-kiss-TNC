#include "main/qth17.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    uint8_t p[333]={6,'R',90,72,2},*q=p;size_t n=333;
    assert(unpack17(&q,&n)==-90&&q==p+4&&n==329&&q[0]==0);
    q=p;p[4]=2;n=330;assert(!unpack17(&q,&n)&&q==p&&n==330);
    p[2]=161;n=333;assert(!unpack17(&q,&n));
    p[0]=0;assert(!unpack17(&q,&n));
    Trace17 e={42,100,1,true};
    assert(!echo17(&e,43,101,1)&&!echo17(&e,42,101,2));
    assert(echo17(&e,42,129,1)&&!echo17(&e,42,129,1));
    e.valid=true;assert(!echo17(&e,42,130,1));
    Hour17 h[168]={0};unsigned v[5];
    for(unsigned i=0;i<=168;i++)tick17(h,3600*i,i==168?5:3);
    summary17(h,3600*168,24,v);
    assert(v[0]==24&&v[1]==24&&v[2]==23&&v[3]==1&&!v[4]);
    summary17(h,3600*168,168,v);assert(v[0]==168&&v[2]==167);
    puts("PASS: RSSI envelope, truncation, relay matching, availability rotation");
}
