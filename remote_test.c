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
    cover_rx(&r,true,50,13);cover_tx(r);
    assert(bucket()->sector[0]==222&&bucket()->direct==1);
    clock_s=3600;put_addr(p+15,"OK1DIG",129);assert(route_read(&r,p,25)==22);
    cover_rx(&r,true,52,15);
    assert(bucket()->rx==1&&!bucket()->direct&&!bucket()->distance);
    assert(!strcmp(neighbors[0].name,"OK1DIG"));
    for(int i=0;i<104;i++)cover_tx(r);
    assert(routed==105);
    clock_s=86400;assert(!bucket()->rx&&!sources[0].hits[0]);
    return coverage_json(NULL);
}
