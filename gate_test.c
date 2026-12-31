#include "main/gate.h"
#include <assert.h>
static void addr(uint8_t *p,const char *s,int flags){
    for(int i=0;i<6;i++)p[i]=(i<strlen(s)?s[i]:' ')<<1;
    p[6]=0x60|flags;
}
int main(void){
    uint8_t p[48]={0};
    addr(p+1,"APRS",0);addr(p+8,"OK1ABC",2);addr(p+15,"WIDE1",129);
    p[22]=3;p[23]=240;memcpy(p+24,">Hello",6);
    Frame f={0};
    assert(convert(&f,p,30,"OK5TVR-10"));
    assert(!strcmp(f.line,"OK1ABC-1>APRS,WIDE1*,qAO,OK5TVR-10:>Hello\r\n"));
    unsigned hash=f.hash;
    addr(p+15,"WIDE2",3);
    assert(convert(&f,p,30,"OK5TVR-10")&&hash==f.hash);
    const char *deny[]={"TCPIP","TCPXX","NOGATE","RFONLY"};
    for(int i=0;i<4;i++){addr(p+15,deny[i],129);assert(!convert(&f,p,30,"OK5TVR-10"));}
    addr(p+15,"WIDE1",129);
    for(const char *x="}?\r\n";*x;x++){p[24]=*x;assert(!convert(&f,p,30,"OK5TVR-10"));}
    p[24]='>';p[23]=0;assert(!convert(&f,p,30,"OK5TVR-10"));
    assert(!verified("# logresp OK5TVR-10 unverified, server test","OK5TVR-10"));
    assert(!verified("# logresp OK5TVR verified, server test","OK5TVR-10"));
    assert(verified("# logresp OK5TVR-10 verified, server test","OK5TVR-10"));
    assert(!address("BAD\r\n")&&!address("OK5TVR-16"));
    puts("PASS: qAO, path, duplicate key, filters, login");
}
