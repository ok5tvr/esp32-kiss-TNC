#include "main/kiss.h"
#include <assert.h>
int main(void){
    Kiss k={0};
    uint8_t a[]={1,0xc0,0,0xdb,0xdc,0xdb,0xdd,0xc0,0xc0,0xdb,1,0xc0};
    for(size_t i=0;i<sizeof a;i++)feed(&k,a[i]);
    assert(k.frames==1&&k.errors==1&&k.data[1]==192&&k.data[2]==219);
    for(int i=0;i<1100;i++)feed(&k,0);
    assert(k.errors==2);
    feed(&k,192);feed(&k,0);
    for(const char *s="APRS  ";*s;s++)feed(&k,*s<<1);
    feed(&k,96);
    for(const char *s="OK5TVR";*s;s++)feed(&k,*s<<1);
    feed(&k,99);feed(&k,3);feed(&k,240);feed(&k,'>');feed(&k,'X');feed(&k,192);
    assert(k.frames==2);
    const unsigned char frame[]="\x00\x82\xa0\xb4\x96\x62\x40\x60"
      "\x9c\x9e\x86\x82\x98\x98\x61\x03\xf0>UV-K1 KISS TNC test";
    for(size_t i=0;i<sizeof(frame)-1;i++)feed(&k,frame[i]);
    feed(&k,192);
    assert(k.tests==1 && k.frames==3);
    for(size_t i=0;i<sizeof(frame)-1;i++)feed(&k,i==18?'X':frame[i]);
    feed(&k,192);
    assert(k.tests==1 && k.frames==4);
}
