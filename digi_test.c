#include "main/tx.h"
#include <assert.h>
static const char own[]="OK5TVR-10";
static const DigiPolicy full={true,true,false,true};
static const DigiPolicy fill={.fill=true};
static const uint8_t payload[]={3,240,'!',192,219,0,13,10};
static size_t packet(uint8_t *p,const char *a,const char *b){
    p[0]=0;put_addr(p+1,"APRS",128);put_addr(p+8,"OK1ABC-9",0);
    put_addr(p+15,a,b?0:1);
    if(b)put_addr(p+22,b,1);
    size_t i=b?29:22;
    memcpy(p+i,payload,sizeof payload);return i+sizeof payload;
}
static size_t unpack(const Tx *t,uint8_t *p){
    assert(t->data[0]==192&&t->data[t->len-1]==192);
    size_t n=0;
    for(unsigned i=1;i<t->len-1;i++){
        unsigned b=t->data[i];if(b==219)b=t->data[++i]==220?192:219;
        p[n++]=b;
    }
    return n;
}
int main(void){
    Tx t;unsigned key,other;uint8_t p[340]={0},q[340]={0};
    size_t n=packet(p,"WIDE2-2",NULL);
    assert(!digi_build(&t,p,n,own,fill,&key));
    assert(digi_build(&t,p,n,own,full,&key));
    assert(unpack(&t,q)==n+7&&ax_equal(q+15,own)&&q[21]==244);
    assert(ax_equal(q+22,"WIDE2-1")&&q[28]==99&&!memcmp(q+29,payload,sizeof payload));
    assert(!digi_build(&t,q,n+7,own,full,&other));
    assert(digi_build(&t,q,n+7,"OK1XYZ",full,&other)&&other==key);
    assert(unpack(&t,p)==n+7&&ax_equal(p+22,"OK1XYZ")&&p[28]==225);
    n=packet(p,"WIDE1-1","WIDE2-1");
    assert(digi_build(&t,p,n,own,fill,&other)&&other==key);
    assert(unpack(&t,q)==n&&ax_equal(q+15,own)&&!memcmp(p+22,q+22,n-22));
    assert(!digi_build(&t,q,n,own,full,&other));
    n=packet(p,"OK1XYZ","WIDE1-1");
    assert(!digi_build(&t,p,n,own,full,&other));
    p[21]|=128;assert(!digi_build(&t,p,n,own,fill,&other));
    n=packet(p,own,"WIDE2-1");
    assert(digi_build(&t,p,n,own,full,&other));
    assert(!digi_build(&t,p,n,"OK5TVR-1",full,&other));
    p[28]|=128;assert(!digi_build(&t,p,n,own,full,&other));
    for(unsigned i=0;i<2;i++){
        n=packet(p,"WIDE1-1",i?"RFONLY":"NOGATE");
        assert(digi_build(&t,p,n,own,fill,&other));
        Frame f;assert(!convert(&f,p,n,own));
    }
    put_addr(p+8,own,0);assert(!digi_build(&t,p,n,own,full,&other));
    const char *bad[]={"RELAY","TRACE","WIDE","WIDE2-3","WIDE3-3","NOGATE","RFONLY","TCPIP"};
    for(unsigned i=0;i<sizeof bad/sizeof *bad;i++){
        n=packet(p,bad[i],"WIDE1-1");assert(!digi_build(&t,p,n,own,full,&other));
    }
    n=packet(p,"WIDE2-2",NULL);
    for(size_t i=0;i<25;i++)assert(!digi_build(&t,p,i,own,full,&other));
    p[22]=0;assert(!digi_build(&t,p,n,own,full,&other));p[22]=3;
    p[23]=1;assert(!digi_build(&t,p,n,own,full,&other));p[23]=240;
    p[0]=1;assert(!digi_build(&t,p,n,own,full,&other));p[0]=0;
    for(unsigned i=0;i<8;i++)put_addr(p+15+7*i,i?"OK1ABC":"WIDE2-2",i==7);
    memcpy(p+71,payload,sizeof payload);
    assert(!digi_build(&t,p,71+sizeof payload,own,full,&other));
    DigiCache c={0};assert(!digi_seen(&c,0,0));digi_mark(&c,key,4);
    assert(digi_seen(&c,key,33)&&!digi_seen(&c,key,34));
    assert(verified("# logresp OK5TVR verified","OK5TVR"));
    assert(originate(&t,own,">test"));
    char coordbuf[32];coord(coordbuf,0,false);double lat,lon;
    assert(!position("",&lat,&lon));
    puts("PASS: digi paths, KISS binary payload, loops, RF-only, malformed and duplicate frames");
}
