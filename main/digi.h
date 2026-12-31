#pragma once
// Port 0 KISS data, FCS already checked and removed by the radio.
typedef struct {bool fill,wide,last_two,direct;} DigiPolicy;
typedef struct {unsigned key,when;bool valid;} DigiEntry;
typedef struct {DigiEntry e[128];unsigned cursor;} DigiCache;

static inline bool digi_seen(DigiCache *c,unsigned key,unsigned ts){
    for(unsigned i=0;i<128;i++)
        if(c->e[i].valid&&c->e[i].key==key&&ts-c->e[i].when<30)return true;
    return false;
}
static inline void digi_mark(DigiCache *c,unsigned key,unsigned ts){
    c->e[c->cursor++%128]=(DigiEntry){key,ts,true};
}
static bool ax_equal(const uint8_t *a,const char *name){
    uint8_t b[7];put_addr(b,name,0);
    return !memcmp(a,b,6)&&!((a[6]^b[6])&30);
}
static bool ax_name_ok(const uint8_t *a){
    bool space=false;
    for(int i=0;i<6;i++){
        unsigned ch=a[i]>>1;
        if(a[i]&1)return false;
        if(ch==' '&&i){space=true;continue;}
        if(space||!((ch>='A'&&ch<='Z')||(ch>='0'&&ch<='9')))return false;
    }
    return memcmp(a,"\x9c\x9e\x86\x82\x98\x98",6)!=0; // NOCALL
}
// Address flags and the entire via field may change at each hop.
static unsigned digi_key(const uint8_t *p,size_t pos,size_t n){
    unsigned h=2166136261u;
    for(size_t i=1;i<=14;i++)h=(h^(i%7?p[i]:p[i]&30))*16777619u;
    for(;pos<n;pos++)h=(h^p[pos])*16777619u;
    return h;
}
static bool digi_build(Tx *t,const uint8_t *p,size_t n,const char *call,
                       DigiPolicy policy,unsigned *key){
    if(n<25||n>329||p[0]||(p[7]&1)||(p[14]&1)||!address(call)||
       !ax_name_ok(p+1)||!ax_name_ok(p+8)||ax_equal(p+8,call))return false;
    size_t i=15,next=0;
    for(;;i+=7){
        if(i>=15+8*7||i+7>n)return false;
        const uint8_t *a=p+i;
        if(!ax_name_ok(a)||ax_equal(a,"TCPIP")||ax_equal(a,"TCPXX"))return false;
        if(a[6]&128){
            if(next||ax_equal(a,call))return false;
        }else{
            if(!next)next=i;
            if(next!=i&&ax_equal(a,call))return false;
        }
        if(a[6]&1)break;
    }
    size_t pos=i+7;
    if(!next||pos+2>=n||n-pos-2>256||p[pos]!=3||p[pos+1]!=240)return false;
    const uint8_t *a=p+next;
    bool insert=policy.wide&&ax_equal(a,"WIDE2-2");
    if(!(insert||(policy.fill&&next==15&&ax_equal(a,"WIDE1-1"))||
         ((policy.wide||policy.last_two)&&ax_equal(a,"WIDE2-1"))||
         (policy.direct&&ax_equal(a,call))))return false;
    if(insert&&(pos==71||n+7>329))return false;
    // Leave all other addresses, control, PID and binary information intact.
    uint8_t raw[328];
    memcpy(raw,p+1,next-1);
    put_addr(raw+next-1,call,128|(insert?0:(a[6]&1)));
    if(insert)put_addr(raw+next+6,"WIDE2-1",a[6]&1);
    memcpy(raw+next+6+(insert?7:0),a+7,n-next-7);
    *key=digi_key(p,pos,n);
    return encode(t,raw,n-1+(insert?7:0));
}
