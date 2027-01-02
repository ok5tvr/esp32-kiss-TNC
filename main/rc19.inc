// Accessed only by the authenticated HTTP handler and the control task under rc_lock.
#include "mbedtls/sha256.h"
#include "mbedtls/platform_util.h"
typedef struct {char owner[10],ops[5][10];uint32_t mask;uint8_t rf,is,public_info;} Policy19;
typedef struct {uint8_t salt[16],hash[100][16];unsigned used;} Card19;
static Card19 card19;
static Policy19 policy19;
static Pending19 pending19;
static SemaphoreHandle_t rc_lock;
static unsigned cooldown19,next_issue19,reply19,action19;
static int deferred19;
static unsigned issues19[5],issue_slot19;
static bool limited19(unsigned t){
    unsigned stamp=issues19[issue_slot19];
    return stamp&&t+1-stamp<3600;
}
static char log19[24][82];
static unsigned seq19;
static void audit19(const Input19 *a,const char *why){
    char *s=log19[seq19++%24];
    if(a)snprintf(s,82,"%us %s %s %s %s",now(),a->is?"IS":"RF",a->src,why,
        !strncmp(a->text,"AUTH ",5)?"AUTH":a->text);
    else snprintf(s,82,"%us WEB %s",now(),why);
}
static bool save19(const char *key19,const void *data,size_t size){
    return nvs_set_blob(nv,key19,data,size)==ESP_OK&&nvs_commit(nv)==ESP_OK;
}
static bool digest19(const Card19 *c,unsigned index,const char *pin,uint8_t out[16]){
    uint8_t msg[25],hash[32];
    memcpy(msg,c->salt,16);msg[16]=index;memcpy(msg+17,pin,8);
    bool ok=mbedtls_sha256(msg,sizeof msg,hash,0)==0;
    if(ok)memcpy(out,hash,16);
    mbedtls_platform_zeroize(msg,sizeof msg);mbedtls_platform_zeroize(hash,sizeof hash);
    return ok;
}
static bool matches19(unsigned index,const char *pin){
    uint8_t h[16];
    if(!index||index>100||!digest19(&card19,index,pin,h))return false;
    volatile unsigned diff=0;
    for(unsigned i=0;i<16;i++)diff|=h[i]^card19.hash[index-1][i];
    mbedtls_platform_zeroize(h,sizeof h);
    return !diff;
}
static bool generate19(char *pins){
    Card19 *c=calloc(1,sizeof *c);
    if(!c)return false;
    esp_fill_random(c->salt,sizeof c->salt);
    bool ok=true;
    for(unsigned i=0;i<100&&ok;i++){
        char code[9];bool dup;
        do{
            uint32_t v;
            do{v=esp_random();}while(v>=4200000000U);
            snprintf(code,sizeof code,"%08u",(unsigned)(v%100000000U));
            dup=false;
            for(unsigned k=0;k<i;k++)if(!memcmp(pins+8*k,code,8)){dup=true;break;}
        }while(dup);
        memcpy(pins+8*i,code,8);
        ok=digest19(c,i+1,code,c->hash[i]);
        mbedtls_platform_zeroize(code,sizeof code);
    }
    ok=ok&&save19("rc_card",c,sizeof *c);
    if(ok)card19=*c;
    free(c);return ok;
}
static bool operator19(const char *src){
    for(int i=0;i<5;i++)if(!strcmp(src,policy19.ops[i]))return true;
    return false;
}
static bool reply_to19(const Input19 *a,const char *s){
    if(paused||updating||!cfg.tx||strlen(s)>67){state22(a->trace,"BLOCK",NULL);return false;}
    char info[82];snprintf(info,sizeof info,":%-9s:%.67s",a->src,s);
    state22(a->trace,"QUEUE",s);
    bool ok;
    if(!a->is){
        Job j={.priority=Q_MSG,.trace=a->trace};
        ok=originate(&j.tx,cfg.call,info)&&submit(&j,"Message");
    }else{
        if(!online){state22(a->trace,"OFFLINE",NULL);return false;}
        Frame f={.at=now(),.local19=true,.trace=a->trace};
        snprintf(f.line,sizeof f.line,"%s>APRS,TCPIP*:%s\r\n",cfg.call,info);
        ok=xQueueSend(queue,&f,0)==pdTRUE;
    }
    if(!ok)state22(a->trace,"TX FULL",NULL);
    return ok;
}
static bool allowed19(int cmd);
static void info19(int cmd,char *s){
    unsigned t=now();
    if(cmd==R_STATUS)snprintf(s,68,"DIGI %s IGATE %s DOWN %s USB %s",digi19()?"ON":"OFF",
        !igate19()?"OFF":online?"ON":"OFFLINE",down19()?"ON":"OFF",usb_state==1?"OK":"OFF");
    if(cmd==R_UPTIME)snprintf(s,68,"UP %ud %uh %um",t/86400,t/3600%24,t/60%60);
    if(cmd==R_VER)strcpy(s,"OK5TVR 0.22.2 ESP32-S3");
    if(cmd==R_HELP){
        s[0]=0;
        for(int i=0;i<R_DOFF;i++)if(allowed19(i)){
            if(*s)strcat(s," ");
            strcat(s,names19[i]);
        }
    }
    if(cmd==R_TEMP){
        int temp=die10,v=mv;
        char c[20]="NA",b[20]="NA";
        if(temp)snprintf(c,sizeof c,"%.1fC",temp/10.0);
        if(v)snprintf(b,sizeof b,"%dmV",v);
        snprintf(s,68,"CHIP %s SUPPLY %s",c,b);
    }
    if(cmd==R_GPS){
        xSemaphoreTake(lock,portMAX_DELAY);Gga18 g=extra18;xSemaphoreGive(lock);
        char sat[16]="NA";
        if(recent_gga18(g,t)&&g.sats>=0)snprintf(sat,sizeof sat,"%d",g.sats);
        snprintf(s,68,"GPS %s SAT %s",!cfg.gps?"OFF":fresh18(fix18(),now())?"FIX":"NO FIX",sat);
    }
    if(cmd==R_HEARD){
        strcpy(s,"HEARD");
        xSemaphoreTake(lock,portMAX_DELAY);
        unsigned seen=0;
        for(int k=0;k<5;k++){
            int best=-1;
            for(int i=0;i<32;i++)if(!(seen&(1u<<i))&&stations[i].call[0]&&
                (best<0||stations[i].last>stations[best].last))best=i;
            if(best<0)break;
            seen|=1u<<best;strcat(s," ");strcat(s,stations[best].call);
        }
        xSemaphoreGive(lock);
    }
    if(cmd==R_STATS||cmd==R_DX){
        unsigned rx=0,tx=0,direct=0,dx=0;char far[10]="";
        xSemaphoreTake(lock,portMAX_DELAY);
        for(unsigned i=0;i<24;i++){
            Bucket *b=hours+i;
            if(t/3600-b->hour>=24)continue;
            rx+=b->rx;tx+=b->tx;direct+=b->direct;
            if(b->far[0]&&b->distance>=dx){dx=b->distance;strcpy(far,b->far);}
        }
        xSemaphoreGive(lock);
        if(cmd==R_STATS)snprintf(s,68,"24H RX %u DIR %u DIGI %u",rx,direct,tx);
        else if(*far)snprintf(s,68,"DX %s %.1fkm",far,dx/1000.0);
        else strcpy(s,"DX NA");
    }
}
static void drop19(unsigned priority){
    xSemaphoreTake(lock,portMAX_DELAY);
    for(unsigned i=0;i<sched_tx.count;){
        if(sched_tx.jobs[i].priority==priority)remove_job(&sched_tx,i);else i++;
    }
    xSemaphoreGive(lock);
}
static bool allowed19(int cmd){
    if(cmd<0||cmd>=R_COUNT||!(policy19.mask&(1u<<cmd)))return false;
    switch(cmd){
    case R_DOFF:case R_DON:return cfg.w1||cfg.wide||cfg.w2||cfg.direct;
    case R_FILL:return cfg.w1;
    case R_WIDE:return cfg.wide;
    case R_IOFF:case R_ION:return cfg.enabled;
    case R_DOWN:return cfg.down;
    case R_TELE:return cfg.trf||(cfg.tis&&online);
    case R_BOOT:case R_USB:return !trial&&!action19;
    default:return true;
    }
}
static bool run19(int cmd,unsigned mins){
    unsigned until=now()+mins*60;
    switch(cmd){
    case R_DOFF:digi_until19=until;drop19(Q_DIGI);break;
    case R_DON:digi_until19=0;break;
    case R_IOFF:igate_until19=until;drop19(Q_IS);break;
    case R_ION:igate_until19=0;break;
    case R_DOWN:down_until19=until;drop19(Q_IS);break;
    case R_FILL:case R_WIDE:mode19=cmd;drop19(Q_DIGI);break;
    case R_BEACON:return beacon();
    case R_TELE:request_sample=true;break;
    case R_USB:case R_BOOT:deferred19=cmd;action19=now()+8;break;
    default:return false;
    }
    return true;
}
// Only the control task accesses this short-lived receipt cache. Never retain PINs.
typedef struct {char src[10],id[6];unsigned at,last;bool is;} Receipt24;
static Receipt24 receipts24[24];
static unsigned cursor24;
static bool receipt24(const Input19 *a,unsigned t,bool create){
    if(!a->msgid[0])return false;
    Receipt24 *hit=NULL;
    for(unsigned i=0;i<24;i++){
        Receipt24 *r=&receipts24[i];
        if(t-r->at<120&&r->is==a->is&&!strcmp(r->src,a->src)&&!strcmp(r->id,a->msgid)){
            hit=r;break;
        }
    }
    if(!hit&&!create)return false;
    if(hit){
        state22(a->trace,"DUP",NULL);
        if(t-hit->last<3){state22(a->trace|ACK24,"RECENT",NULL);return true;}
    }
    Receipt24 *r=hit?hit:&receipts24[cursor24++%24];
    if(!hit){
        strcpy(r->src,a->src);strcpy(r->id,a->msgid);
        r->at=t;r->is=a->is;
    }
    r->last=t;
    Input19 ack={.is=a->is,.trace=a->trace|ACK24};
    strcpy(ack.src,a->src);
    char body[9];snprintf(body,sizeof body,"ack%.5s",a->msgid);
    reply_to19(&ack,body);
    return hit!=NULL;
}
static void process19(const Input19 *a){
    unsigned t=now(),mins=0;
    const char *stop=!enabled19?"OFF":!cfg.tx?"TX OFF":paused?"STOP":updating?"OTA":
        t-a->at>5?"STALE":(a->is?!policy19.is:!policy19.rf)?"CHANNEL":
        (!a->is&&usb_state!=1)?"USB":NULL;
    if(stop){state22(a->trace,stop,NULL);return;}
    bool auth=!strncmp(a->text,"AUTH ",5);
    int cmd=command19(a->text,&mins);
    bool info=cmd>=0&&cmd<R_DOFF;
    if(!(info&&policy19.public_info)&&!operator19(a->src)){state22(a->trace,"DENIED",NULL);audit19(a,"DENIED");return;}
    if(receipt24(a,t,false))return;
    if(pending19.idx&&t>=pending19.until){audit19(&pending19.req,"EXPIRED");pending19.idx=0;}
    char s[68]="";
    if(auth){
        if(!auth19(&pending19,a,t)||a->at<pending19.req.at){state22(a->trace,"NO MATCH",NULL);audit19(a,"NO MATCH");return;}
        receipt24(a,t,true);
        unsigned index=pending19.idx;
        if(!matches19(index,strrchr(a->text,' ')+1)){
            state22(a->trace,"BAD PIN",NULL);audit19(a,"BAD PIN");
            if(++pending19.wrong>=3){
                pending19.idx=0;cooldown19=t+900;
                nvs_set_u8(nv,"rc_block",1);nvs_commit(nv);
            }
            return;
        }
        Input19 req=pending19.req;
        pending19.idx=0;
        cmd=command19(req.text,&mins);
        bool ok=allowed19(cmd)&&run19(cmd,mins);
        audit19(&req,ok?"OK":"FAILED");
        snprintf(s,sizeof s,"%s %02u %s",ok?"OK":"FAILED",index,req.text);
        reply_to19(a,s);return;
    }
    if(!allowed19(cmd)){
        state22(a->trace,cmd>=0&&(policy19.mask&(1u<<cmd))?"LOCAL":"DISABLED",NULL);
        audit19(a,"DISABLED");return;
    }
    receipt24(a,t,true);
    if(t<reply19&&info){state22(a->trace,"RATE",NULL);return;}
    if(info){
        info19(cmd,s);reply19=t+10;
        audit19(a,reply_to19(a,s)?"REPLY":"BUSY");return;
    }
    if(limited19(t)||pending19.idx||t<next_issue19||t<cooldown19||card19.used>=100){
        state22(a->trace,t<cooldown19?"LOCK":pending19.idx?"PENDING":card19.used>=100?"CARD":"LIMIT",NULL);
        audit19(a,"BUSY");return;
    }
    // Reserve in flash BEFORE emitting a challenge. No pending state survives boot.
    unsigned index=++card19.used;
    if(!save19("rc_card",&card19,sizeof card19)){
        card19.used=100;state22(a->trace,"FLASH ERROR",NULL);audit19(a,"FLASH ERROR");return;
    }
    pending19=(Pending19){.req=*a,.idx=index,.until=t+120};
    issues19[issue_slot19]=t+1;
    issue_slot19=(issue_slot19+1)%5;
    next_issue19=t+60;reply19=t+10;
    snprintf(s,sizeof s,"CONFIRM %s KEY %02u",a->text,index);
    if(!reply_to19(a,s)){pending19.idx=0;audit19(a,"BUSY");}
    else audit19(a,"ISSUED");
}
static void task19(void *arg){
    Input19 a;
    for(;;){
        bool got=xQueueReceive(inbox19,&a,pdMS_TO_TICKS(500))==pdTRUE;
        xSemaphoreTake(rc_lock,portMAX_DELAY);
        if(got){process19(&a);mbedtls_platform_zeroize(&a,sizeof a);}
        if(cooldown19&&now()>=cooldown19){
            cooldown19=0;nvs_set_u8(nv,"rc_block",0);nvs_commit(nv);
        }
        if(pending19.idx&&now()>=pending19.until){audit19(&pending19.req,"EXPIRED");pending19.idx=0;}
        if(action19&&now()>=action19){
            action19=0;
            if(!paused&&!updating&&!trial){
                if(deferred19==R_BOOT)esp_restart();
                else reset_port=true;
            }
        }
        xSemaphoreGive(rc_lock);
    }
}
static bool valid_policy19(cJSON *j,Policy19 *p){
    const cJSON *ops=cJSON_GetObjectItem(j,"ops");
    double mask=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"mask"));
    if(!cJSON_IsArray(ops)||cJSON_GetArraySize(ops)>5||!(mask>=0&&mask<(1u<<R_COUNT)&&mask==floor(mask)))return false;
    p->mask=(unsigned)mask;
    strcpy(p->owner,cfg.call);
    p->rf=cJSON_IsTrue(cJSON_GetObjectItem(j,"rf"));
    p->is=cJSON_IsTrue(cJSON_GetObjectItem(j,"is"));
    p->public_info=cJSON_IsTrue(cJSON_GetObjectItem(j,"public"));
    for(int i=0;i<cJSON_GetArraySize(ops);i++){
        const char *name=cJSON_GetStringValue(cJSON_GetArrayItem(ops,i));
        if(!name||!address(name)||!strcmp(name,cfg.call)||!strncmp(name,"NOCALL",6))return false;
        strcpy(p->ops[i],name);
    }
    return !(p->rf||p->is)||(cfg.tx&&address(cfg.call)&&(!p->is||cfg.enabled)&&
        (p->ops[0][0]||(p->public_info&&mask<(1u<<R_DOFF))));
}
static void cancel19(void){
    pending19.idx=0;action19=0;
    xQueueReset(inbox19);
}
static void init19(void){
    card19.used=100;
    rc_lock=xSemaphoreCreateMutex();
    inbox19=xQueueCreate(5,sizeof(Input19));
    if(!rc_lock||!inbox19||xTaskCreate(task19,"aprs-rc",6144,NULL,2,NULL)!=pdPASS){
        rc_lock=NULL;return;
    }
    xSemaphoreTake(rc_lock,portMAX_DELAY);
    size_t n=sizeof card19;
    if(nvs_get_blob(nv,"rc_card",&card19,&n)!=ESP_OK||n!=sizeof card19||card19.used>100)card19.used=100;
    n=sizeof policy19;
    if(nvs_get_blob(nv,"rc_policy",&policy19,&n)!=ESP_OK||n!=sizeof policy19||
       !cfg.tx||strcmp(policy19.owner,cfg.call))policy19=(Policy19){0};
    uint8_t blocked19=0;
    if(nvs_get_u8(nv,"rc_block",&blocked19)==ESP_OK&&blocked19)cooldown19=900;
    enabled19=policy19.rf||policy19.is;
    xSemaphoreGive(rc_lock);
}
static unsigned left19(unsigned until,unsigned t){return until>t?until-t:0;}
static esp_err_t web19(httpd_req_t *r,cJSON *j){
    const char *action=cJSON_GetStringValue(cJSON_GetObjectItem(j,"action"));
    if(!action||!rc_lock||updating||!xSemaphoreTake(rc_lock,pdMS_TO_TICKS(1000)))
        return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Unavailable");
    char pins[801]={0};
    bool ok=true;
    if(!strcmp(action,"save")){
        Policy19 p={0};
        ok=valid_policy19(j,&p)&&save19("rc_policy",&p,sizeof p);
        if(ok){
            policy19=p;enabled19=p.rf||p.is;
            cancel19();
            if(!enabled19){mode19=0;digi_until19=0;igate_until19=0;down_until19=0;}
            audit19(NULL,"POLICY");
        }
    }else if(!strcmp(action,"generate")){
        ok=address(cfg.call)&&generate19(pins);
        if(ok){cancel19();audit19(NULL,"NEW CARD");}
    }else if(!strcmp(action,"revoke")){
        cancel19();memset(&card19,0,sizeof card19);card19.used=100;
        ok=save19("rc_card",&card19,sizeof card19);
        audit19(NULL,ok?"REVOKED":"FLASH ERROR");
    }else if(!strcmp(action,"reset")){
        cancel19();mode19=0;digi_until19=0;igate_until19=0;down_until19=0;
        audit19(NULL,"RESTORE LOCAL");
    }else if(strcmp(action,"status"))ok=false;
    cJSON *o=ok?cJSON_CreateObject():NULL;
    if(o){
        unsigned t=now();
        cJSON_AddBoolToObject(o,"rf",policy19.rf);cJSON_AddBoolToObject(o,"is",policy19.is);
        cJSON_AddBoolToObject(o,"public",policy19.public_info);
        cJSON_AddNumberToObject(o,"mask",policy19.mask);
        cJSON_AddNumberToObject(o,"remaining",100-card19.used);
        cJSON_AddNumberToObject(o,"locked",left19(cooldown19,t));
        cJSON_AddNumberToObject(o,"pending",pending19.idx);
        cJSON_AddNumberToObject(o,"digi",left19(digi_until19,t));
        cJSON_AddNumberToObject(o,"igate",left19(igate_until19,t));
        cJSON_AddNumberToObject(o,"down",left19(down_until19,t));
        cJSON_AddStringToObject(o,"mode",mode19==R_FILL?"FILL":mode19==R_WIDE?"WIDE":"LOCAL");
        char id[12];snprintf(id,sizeof id,"%02X%02X%02X",card19.salt[0],card19.salt[1],card19.salt[2]);
        cJSON_AddStringToObject(o,"card",id);
        cJSON_AddStringToObject(o,"call",cfg.call);
        cJSON *ops=cJSON_AddArrayToObject(o,"ops"),*logs=cJSON_AddArrayToObject(o,"log");
        for(int i=0;i<5;i++)if(*policy19.ops[i])cJSON_AddItemToArray(ops,cJSON_CreateString(policy19.ops[i]));
        for(unsigned i=0;i<24&&i<seq19;i++)cJSON_AddItemToArray(logs,cJSON_CreateString(log19[(seq19-1-i)%24]));
        cJSON *history=cJSON_AddArrayToObject(o,"commands");
        xSemaphoreTake(lock,portMAX_DELAY);
        unsigned head22=serial22;
        xSemaphoreGive(lock);
        for(unsigned i=0;i<RC_ROWS&&i<head22;i++){
            xSemaphoreTake(lock,portMAX_DELAY);
            Trace22 p=rows22[(head22-i)%RC_ROWS];
            xSemaphoreGive(lock);
            if(p.id!=head22-i)continue;
            const char *fields[]={p.src,p.dst,p.is?"IS":"RF",p.command,status22(&p,t),p.reply};
            cJSON *row=cJSON_CreateStringArray(fields,6);
            if(!row)break;
            cJSON_AddItemToArray(row,cJSON_CreateNumber(t>=p.at?t-p.at:0));
            char ack[40]="";
            if(p.msgid[0]){
                const char *st=p.ackstate?p.ackstate:"-";
                if(!strcmp(st,"QUEUE")&&t-p.at>25)st="NO TX";
                snprintf(ack,sizeof ack,"%s · %s",p.msgid,st);
            }
            cJSON_AddItemToArray(row,cJSON_CreateString(ack));
            cJSON_AddItemToArray(history,row);
        }
        if(*pins)cJSON_AddStringToObject(o,"pins",pins);
    }
    xSemaphoreGive(rc_lock);
    mbedtls_platform_zeroize(pins,sizeof pins);
    if(!o)return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Check settings, TX, APRS-IS, flash");
    char *json=cJSON_PrintUnformatted(o);
    char *secret=cJSON_GetStringValue(cJSON_GetObjectItem(o,"pins"));
    if(secret)mbedtls_platform_zeroize(secret,strlen(secret));
    cJSON_Delete(o);
    if(!json)return httpd_resp_send_500(r);
    httpd_resp_set_type(r,"application/json");
    esp_err_t result=httpd_resp_sendstr(r,json);
    mbedtls_platform_zeroize(json,strlen(json));cJSON_free(json);
    return result;
}
