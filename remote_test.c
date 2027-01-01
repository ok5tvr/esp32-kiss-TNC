#include <assert.h>
#include "main/scheduler.h"
#include <math.h>
#define lock 0
#define portMAX_DELAY 0
#define xSemaphoreTake(a,b) ((void)0)
#define xSemaphoreGive(a) ((void)0)
typedef int esp_err_t;
typedef int httpd_req_t;
#define ESP_OK 0
#define ESP_FAIL -1
#define httpd_resp_set_type(a,b) ((void)0)
static int httpd_resp_send_chunk(int *req,const char *s,int n){
    if(n)fwrite(s,1,n,stdout);
    return 0;
}
static struct {bool loc;double lat,lon;char call[10];} cfg={true,49,13,"OK5TVR"};
static unsigned clock_s;
static unsigned now(void){return clock_s;}
#define log15(...) ((void)0)
#include "main/coverage.inc"
int main(void){
    Scheduler q={0};Job j={.priority=Q_TEL},out;
    for(int i=0;i<8;i++)assert(enqueue(&q,&j));
    assert(!enqueue(&q,&j));
    for(int i=3;i>=0;i--){j.priority=i;assert(enqueue(&q,&j));}
    assert(q.full==5&&q.count==8&&!dequeue(&q,199,500,2,&out));
    assert(!cancel_job(&q,0,0)&&cancel_job(&q,0,1)&&q.count==7);
    assert(dequeue(&q,200,500,2,&out)&&out.priority==1);
    assert(!dequeue(&q,699,500,2,&out));
    assert(dequeue(&q,700,500,2,&out)&&out.priority==2);
    assert(!dequeue(&q,1200,500,2,&out)&&q.limited==5);
    j.ms=60000;assert(enqueue(&q,&j));
    assert(dequeue(&q,60200,500,2,&out));
    assert(enqueue(&q,&j)&&!dequeue(&q,65000,500,2,&out)&&q.expired==1);
    uint8_t p[25]={0};
    put_addr(p+1,"APRS",128);put_addr(p+8,"OK1ABC-9",0);put_addr(p+15,"WIDE2-2",1);
    p[22]=3;p[23]=240;p[24]='>';
    Route r={0};
    for(int i=0;i<25;i++)assert(!route_read(&r,p,i));
    assert(route_read(&r,p,25)==22);
    char path[112];path_text(&r,true,path);assert(!strcmp(path,"OK5TVR*,WIDE2-1"));
    uint8_t sample[300]={0};
    memcpy(sample,p,22);sample[22]=3;sample[23]=240;
#define REPORT(text) do{memcpy(sample+24,text,sizeof(text)-1);observe_rf(sample,24+sizeof(text)-1);}while(0)
    REPORT("!5000.00N/01300.00E>");
    cover_tx(r);
    assert(bucket()->sector[0]==111195&&bucket()->direct==1&&bucket()->positions==1);
    put_addr(sample+15,"OK1DIG",129);
    REPORT("!5000.00N/01300.00E>");
    assert(bucket()->dup==1&&bucket()->rx==1);
    REPORT("!5200.00N/01300.00E>");
    assert(bucket()->distance==111195&&bucket()->direct==1&&bucket()->rx==2);
    // Last direct fix must survive a later, more distant, relayed fix.
    bool found=false;
    for(int i=0;i<64;i++)if(!strcmp(fixes[i].call,"OK1ABC-9")){
        assert(fixes[i].lat==50);found=true;
    }
    assert(found);
    put_addr(sample+15,"RFONLY",1);
    REPORT("!4900.00N/01400.00E>");
    assert(bucket()->sector[9]>72000&&bucket()->sector[9]<74000);
    put_addr(sample+15,"NOGATE",1);
    REPORT("!4900.00N/01200.00E>");
    assert(bucket()->sector[27]>72000&&bucket()->positions==3);
    REPORT("!0000.00N/00000.00E>");
    REPORT(">station status");
    assert(bucket()->positions==3&&bucket()->distance==111195);
    unsigned rx0=bucket()->rx;
    put_addr(sample+15,"TCPIP",1);
    REPORT("!1000.00N/01300.00E>");
    put_addr(sample+15,"WIDE1-1",1);
    REPORT("}TEST>APRS:!1000.00N/01300.00E>");
    put_addr(sample+8,"OK5TVR",0);
    REPORT("!1000.00N/01300.00E>");
    assert(bucket()->rx==rx0);
    put_addr(sample+8,"OK1XYZ",0);
    clock_s=3599;put_addr(sample+15,"OK1DIG",129);
    REPORT("!4800.00N/01300.00E>");
    assert(bucket()->rx==rx0+1);
    clock_s=3600;put_addr(sample+15,"WIDE1-1",1);
    REPORT("!4800.00N/01300.00E>");
    assert(bucket()->dup==1&&bucket()->direct==1&&bucket()->rx==1&&hours[0].rx==rx0);
    assert(bucket()->azimuth==180&&bucket()->sector[18]==111195);
    cfg.loc=false;
    REPORT("!4500.00N/01300.00E>");
    cfg.loc=true;
    assert(bucket()->distance==111195&&bucket()->positions==2);
    put_addr(sample+15,"OK1DIG",129);
    REPORT("!5200.00N/01500.00E>");
    assert(bucket()->rx==3&&bucket()->direct==2&&bucket()->distance==111195);
    assert(!strcmp(neighbors[0].name,"OK1DIG"));
    for(int i=0;i<104;i++)cover_tx(r);
    assert(routed==105);
    clock_s=86400;assert(!bucket()->rx&&!sources[0].hits[0]);
    put_addr(sample+8,"OK2TST",1);
    memcpy(sample+15,"\x03\xf0!4900.01N/01300.00E>",22);
    observe_rf(sample,37);
    assert(bucket()->sector[0]==19&&bucket()->direct==1);
    return coverage_json(NULL);
}
