#pragma once
#include "tx.h"
enum {Q_DIGI,Q_MSG,Q_IS,Q_BCN,Q_TEL,Q_SIZE=8};
typedef struct {unsigned at;char src[10];uint8_t path[56],used,count;} Route;
typedef struct {Tx tx;Route route;unsigned priority,key,ms,rxid,trace;} Job;
typedef struct {
    Job jobs[Q_SIZE];unsigned count,full,cancelled,expired,limited;
    unsigned times[60],cursor,sent,last;
} Scheduler;
static inline void remove_job(Scheduler *q,unsigned i){
    --q->count;
    memmove(q->jobs+i,q->jobs+i+1,(q->count-i)*sizeof(Job));
}
static inline bool enqueue(Scheduler *q,const Job *job){
    unsigned i=0;
    while(i<q->count&&q->jobs[i].priority<=job->priority)i++;
    if(q->count==Q_SIZE){
        q->full++;
        if(i==Q_SIZE)return false;
        q->count--;
    }
    memmove(q->jobs+i+1,q->jobs+i,(q->count-i)*sizeof(Job));
    q->jobs[i]=*job;q->count++;return true;
}
static inline bool cancel_job(Scheduler *q,unsigned key,unsigned used){
    for(unsigned i=0;i<q->count;i++){
        Job *j=q->jobs+i;
        if(j->priority==Q_DIGI&&j->key==key&&used>j->route.used){
            remove_job(q,i);q->cancelled++;return true;
        }
    }
    return false;
}
static inline bool dequeue(Scheduler *q,unsigned ms,unsigned gap,unsigned limit,Job *out){
    for(unsigned i=0;i<q->count;){
        Job *j=q->jobs+i;
        if(ms-j->ms>=(j->priority==Q_DIGI?5000u:15000u)){q->expired++;remove_job(q,i);}
        else i++;
    }
    if(!q->count||(q->sent&&ms-q->last<gap))return false;
    if(q->jobs[0].priority==Q_DIGI&&ms-q->jobs[0].ms<200)return false;
    if(q->sent>=limit&&ms-q->times[(q->cursor+60-limit)%60]<60000){
        q->limited+=q->count;q->count=0;return false;
    }
    *out=q->jobs[0];remove_job(q,0);
    q->last=ms;q->times[q->cursor]=ms;q->cursor=(q->cursor+1)%60;
    if(q->sent<60)q->sent++;
    return true;
}
static inline void call_text(char *dst,const uint8_t *a){
    unsigned n=0;
    while(n<6&&a[n]!=64){dst[n]=a[n]>>1;n++;}
    dst[n]=0;
    unsigned id=(a[6]>>1)&15;
    if(id)sprintf(dst+n,"-%u",id);
}
// Extract only validated AX.25 UI paths, even if this hop is no longer for us.
static inline size_t route_read(Route *r,const uint8_t *p,size_t n){
    if(n<18||n>329||p[0]||(p[7]&1)||!ax_name_ok(p+1)||!ax_name_ok(p+8))return 0;
    size_t i=15;
    r->used=r->count=0;
    call_text(r->src,p+8);
    while(!(p[i-1]&1)){
        if(i+7>n||r->count==8||!ax_name_ok(p+i))return 0;
        if(p[i+6]&128){
            if(r->used!=r->count)return 0;
            r->used++;
        }
        memcpy(r->path+i-15,p+i,7);r->count++;i+=7;
    }
    return i+2<n&&p[i]==3&&p[i+1]==240?i:0;
}
