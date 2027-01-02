#pragma once
// Only normalized commands and locally generated replies. Never store an AUTH body.
enum {RC_ROWS=24};
// Tag ACK jobs so transport completion never overwrites the command result.
#define ACK24 (1u<<31)
typedef struct {
    unsigned id,at;
    char src[10],dst[10],command[32],reply[68];
    const char *status,*ackstate;
    char msgid[6];
    bool is;
} Trace22;
static Trace22 rows22[RC_ROWS];
static unsigned serial22;
static void received22(Input19 *a,const char *dst,const char *command){
    xSemaphoreTake(lock,portMAX_DELAY);
    if(serial22==ACK24-1)serial22=0;
    a->trace=++serial22;
    Trace22 *p=rows22+a->trace%RC_ROWS;
    *p=(Trace22){.id=a->trace,.at=a->at,.is=a->is,.status="RX"};
    strcpy(p->msgid,a->msgid);strcpy(p->src,a->src);strcpy(p->dst,dst);
    strcpy(p->command,!strncmp(command,"AUTH",4)?"AUTH":command);
    xSemaphoreGive(lock);
}
static void state22(unsigned id,const char *status,const char *reply){
    bool ack=(id&ACK24)!=0;
    id&=~ACK24;
    if(!id)return;
    xSemaphoreTake(lock,portMAX_DELAY);
    Trace22 *p=rows22+id%RC_ROWS;
    if(p->id==id&&ack)p->ackstate=status;
    else if(p->id==id){
        p->status=status;
        if(reply)snprintf(p->reply,sizeof p->reply,"%.67s",reply);
    }
    xSemaphoreGive(lock);
}
static const char *status22(const Trace22 *p,unsigned t){
    if(!strcmp(p->status,"QUEUE")&&t-p->at>25)return "NO TX";
    if(!strcmp(p->status,"RX")&&t-p->at>6)return "DROPPED";
    return p->status;
}
