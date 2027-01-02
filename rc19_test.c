// Run the production OTP state machine with fake transport, time, flash and hardware.
#include <assert.h>
#include <stdatomic.h>
#include <openssl/sha.h>
#include "main/rc19.h"
#include "main/gate.h"
#include "main/gps18.h"
#include "main/scheduler.h"
#define SemaphoreHandle_t void*
#define ESP_OK 0
#define pdTRUE 1
#define xSemaphoreTake(a,b) ((void)0)
#define xSemaphoreGive(a) ((void)0)
static int commit19(void){return 0;}
#define nvs_commit(a) commit19()
#define nvs_set_u8(a,b,c) ((void)0)
#define mbedtls_platform_zeroize(a,b) memset(a,0,b)
#define mbedtls_sha256(m,n,h,z) (SHA256(m,n,h)?0:1)
#define esp_random() ((uint32_t)rand())
#define esp_fill_random(a,n) memset(a,42,n)
static struct {bool gps,tx,down,w1,w2,wide,direct,enabled,trf,tis; char call[10];} cfg={.tx=true,.w1=true,.call="OK5TVR-10"};
static unsigned clock19,action_count;
static unsigned now(void){return clock19;}
static bool updating,paused,online,trial,request_sample,reset_port,enabled19;
static unsigned digi_until19,igate_until19,down_until19,mode19,mv,die10;
static int usb_state=1;
static bool digi19(void){return now()>=digi_until19;}
static bool down19(void){return false;}
static bool igate19(void){return false;}
static bool beacon(void){action_count++;return true;}
static Gga18 extra18;
static Fix18 fix18(void){return (Fix18){0};}
typedef struct {unsigned hour,rx,tx,direct,distance;char far[10];} Bucket;static Bucket hours[24];
static struct {char call[10];unsigned last;} stations[32];
static Scheduler sched_tx;
static char answer[128],ackBody[128];static unsigned acks,answers;
#include "main/rc_trace.h"
static bool submit(Job *j,const char *label){
    size_t len=j->tx.len-19;
    assert(len<sizeof answer);
    memcpy(answer,j->tx.data+18,len);answer[len]=0;
    if(j->trace&ACK24){acks++;strcpy(ackBody,answer);state22(j->trace,"TNC",NULL);}
    else answers++;
    return true;
}
#define xQueueSend(a,b,c) 1
static unsigned char flash[2048];
static int fail;
static int save(const void *p,size_t n){assert(n<=sizeof flash);if(!fail)memcpy(flash,p,n);return fail;}
#define nvs_set_blob(a,b,c,d) save(c,d)
#include "rc19_sim.inc"
#include <strings.h>
static bool inbox19=true;
static Input19 inboxCopy;
#undef xQueueSend
#define xQueueSend(a,b,c) (inboxCopy=*(b),1)
#include "trace22_sim.inc"
#define LAST22 rows22[serial22%RC_ROWS]
static void trace_test(void){
    assert(!take19("OK5TVR-7",":OK5TVR-10:DX",false));
    assert(!strcmp(LAST22.status,"OFF"));
    enabled19=true;
    policy19=(Policy19){.rf=true,.ops={"OK5TVR-7"},.mask=1<<R_DX};
    assert(take19("OK5TVR-7",":OK5TVR-10: dx {12}34",false));
    process19(&inboxCopy);
    assert(strstr(answer,"DX NA")&&!strcmp(LAST22.status,"QUEUE"));
    assert(!strcmp(status22(&LAST22,26),"NO TX"));
    state22(inboxCopy.trace,"TNC",NULL);
    assert(!strcmp(LAST22.status,"TNC"));
    assert(acks==1&&answers==1&&!strcmp(ackBody,":OK5TVR-7 :ack12"));
    assert(!strcmp(LAST22.ackstate,"TNC"));
    assert(take19("OK5TVR-7",":OK5TVR-10:DX{12}34",false));
    process19(&inboxCopy);assert(acks==1&&!strcmp(LAST22.status,"DUP"));
    clock19=4;
    assert(take19("OK5TVR-7",":OK5TVR-10:DX{12}34",false));
    process19(&inboxCopy);assert(acks==2&&answers==1&&!strcmp(LAST22.status,"DUP"));
    assert(take19("OK5TVR-7",":OK5TVR-10:DX",false));
    process19(&inboxCopy);assert(acks==2&&!strcmp(LAST22.status,"RATE"));
    assert(!take19("OK5TVR-7",":OK5TVR-10:ack12",false));
    assert(!take19("OK5TVR-7",":OK5TVR-10:rej12",false));
    puts("PASS ACK, duplicate suppression, repeated ACK, no ACK loops");
    assert(take19("OK5TVR-8",":OK5TVR-10:DX",false));
    process19(&inboxCopy);assert(!strcmp(LAST22.status,"DENIED"));
    assert(!take19("OK5TVR-7",":OK5TVR-11:DX",false));
    assert(!strcmp(LAST22.status,"SSID"));
    assert(take19("OK5TVR-7",":OK5TVR-10:AUTH 01 12345678",false));
    assert(!strcmp(LAST22.command,"AUTH"));
    policy19.public_info=true;policy19.mask=(1u<<R_DOFF)-1-(1u<<R_GPS);
    const char *queries[]={"DX{1\r","DX{123}AB  \r\n","?dx?","HELP{a1}","help?\t","HELP{001}01"};
    for(unsigned i=0;i<sizeof queries/sizeof *queries;i++){
        uint8_t frame[128]={0};
        put_addr(frame+1,"APRS",128);put_addr(frame+8,"OK1ABC-3",1);
        frame[15]=3;frame[16]=240;
        int n=snprintf((char*)frame+17,111,":OK5TVR-10:%s",queries[i]);
        clock19+=11;
        assert(rf19(frame,17+n+(i==2)));
        process19(&inboxCopy);
        if(i==3)assert(!strcmp(ackBody,":OK1ABC-3 :acka1"));
        assert(!strcmp(LAST22.status,"QUEUE")&&strstr(answer,i<3?"DX NA":"HELP")&&!strstr(answer,"GPS"));
    }
    assert(!take19("OK1ABC-3",":OK5TVR-10:HELP{123456",false)&&!strcmp(LAST22.status,"ID"));
    assert(!take19("OK1ABC-3",":OK5TVR-10:DX REBOOT",false)&&!strcmp(LAST22.status,"EXTRA"));
    assert(!take19("OK1ABC-3",":OK5TVR-10:REBOOT?\r",false));
    assert(take19("OK1ABC-3",":OK5TVR-10:REBOOT",false));
    process19(&inboxCopy);assert(!strcmp(LAST22.status,"DENIED"));
    assert(take19("OK1ABC-3",":OK5TVR-10:DX",true));
    process19(&inboxCopy);assert(!strcmp(LAST22.status,"CHANNEL"));
    puts("PASS public RF queries from non-admin, CR/LF, padding, reply ACK, HELP mask, action isolation");
    clock19=0;reply19=0;enabled19=false;
    puts("PASS DX, reply-ack, timeout, TNC, rate, denied, SSID, redaction");
}
static void send19(const char *s,bool is){
    Input19 a={.at=clock19,.src="OK5TVR-7",.is=is};
    strcpy(a.text,s);process19(&a);
}
int main(void){
    trace_test();
    char pins[801]={0},auth[32],out[32];
    assert(generate19(pins)&&digits19(pins,800));
    for(unsigned i=0;i<100;i++)
        for(unsigned j=0;j<i;j++)assert(memcmp(pins+i*8,pins+j*8,8));
    policy19=(Policy19){.rf=true,.is=true,.mask=(1<<R_COUNT)-1,.ops={"OK5TVR-7"}};
    assert(text19("digi off 30{123",out)&&!strcmp(out,"DIGI OFF 30"));
    unsigned m;
    assert(command19("DIGI OFF 0",&m)<0&&command19("IGATE OFF 181",&m)<0);
    send19("BEACON",false);assert(!pending19.idx);
    enabled19=true;
    send19("BEACON",false);assert(pending19.idx==1&&strstr(answer,"KEY 01"));
    snprintf(auth,sizeof auth,"AUTH 01 %.8s",pins);
    send19(auth,true);assert(!action_count);
    Input19 wrong={.src="OK5TVR-9"};strcpy(wrong.text,auth);process19(&wrong);
    assert(!action_count);
    send19("REBOOT",false);send19(auth,false);send19(auth,false);assert(action_count==1&&!action19);
    clock19=70;send19("BEACON",false);
    assert(pending19.idx==2);
    pending19=(Pending19){0};memcpy(&card19,flash,sizeof card19);
    assert(card19.used==2);
    snprintf(auth,sizeof auth,"AUTH 02 %.8s",pins+8);
    send19(auth,false);assert(action_count==1);
    clock19=140;send19("BEACON",false);clock19+=120;
    snprintf(auth,sizeof auth,"AUTH 03 %.8s",pins+16);send19(auth,false);assert(action_count==1);
    send19("DIGI OFF 30",false);assert(pending19.idx==4);
    snprintf(auth,sizeof auth,"AUTH 04 %.8s",pins+24);
    send19(auth,false);assert(!digi19());clock19+=1800;assert(digi19());
    card19.used=99;send19("BEACON",false);assert(pending19.idx==100);
    snprintf(auth,sizeof auth,"AUTH 100 %.8s",pins+792);
    auth[9]=auth[9]=='0'?'1':'0';
    for(int i=0;i<3;i++)send19(auth,false);
    assert(cooldown19==clock19+900&&!pending19.idx);
    clock19+=901;assert(limited19(clock19));clock19+=3600;assert(!limited19(clock19));send19("BEACON",false);assert(!pending19.idx);
    card19.used=0;fail=1;send19("BEACON",false);assert(!pending19.idx&&card19.used==100);
    puts("PASS 100 unique PINs, binding, replay, reboot, expiry, timer, lockout, flash failure");
}
