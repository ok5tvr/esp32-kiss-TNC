#include "main/tx.h"
#include <assert.h>
int main(void){
    Tx t;
    unsigned key;
    assert(originate(&t,"OK5TVR-10",":OK1ABC   :Test"));
    assert(t.data[0]==192&&t.data[1]==0&&t.data[t.len-1]==192);
    assert(!originate(&t,"INVALID","x"));
    assert(!originate(&t,"OK5TVR","a\rb"));
    assert(originate(&t,"OK5TVR","\xc0\xdb"));
    assert(!memcmp(t.data+18,"\xdb\xdc\xdb\xdd",4));
    uint8_t p[25]={0};
    put_addr(p+1,"APRS",128);put_addr(p+8,"OK1ABC",0);
    put_addr(p+15,"WIDE1-1",1);p[22]=3;p[23]=240;p[24]='>';
    Frame f;
    assert(convert(&f,p,sizeof p,"OK5TVR"));
    assert(!digi_build(&t,p,sizeof p,"OK5TVR",(DigiPolicy){.fill=false,.last_two=true},&key));
    assert(digi_build(&t,p,sizeof p,"OK5TVR",(DigiPolicy){.fill=true,.last_two=false},&key));
    assert(t.data[22]==225);
    put_addr(p+15,"WIDE2-1",1);
    assert(digi_build(&t,p,sizeof p,"OK5TVR",(DigiPolicy){.fill=false,.last_two=true},&key));
    p[21]|=128;assert(!digi_build(&t,p,sizeof p,"OK5TVR",(DigiPolicy){.fill=true,.last_two=true},&key));
    put_addr(p+15,"WIDE2-2",1);assert(!digi_build(&t,p,sizeof p,"OK5TVR",(DigiPolicy){.fill=true,.last_two=true},&key));
    double a,b;char s[32];
    assert(position("!4930.00N/01315.00E#",&a,&b)&&a==49.5&&b==13.25);
    assert(!position("!4960.00N/01315.00E#",&a,&b));
    coord(s,-13.25,true);assert(!strcmp(s,"01315.00W"));
    assert(verified("# logresp OK5TVR verified","OK5TVR"));
    puts("PASS: KISS TX, WIDE1-1, WIDE2-1, position");
}
