// Accessed under lock, except atomic status and counters.
static Trace17 pending17[64];
static unsigned tail17,confirmed17;
static uint64_t airtime17;
static struct {char call[10];unsigned n;} relays17[16];
static void sent17(const Job *j){
    xSemaphoreTake(lock,portMAX_DELAY);
    if(j->priority==Q_DIGI){
        ids18[tail17%64]=j->rxid;mark18(j->rxid,NULL);
        pending17[tail17++%64]=(Trace17){j->key,now(),j->route.used,true};
    }
    unsigned octets=0;
    for(unsigned i=1;i+1<j->tx.len;i++)if(j->tx.data[i]!=219)octets++;
    // Skip command, add FCS and closing flag. Assume 300 ms preamble, 1200 bit/s.
    airtime17+=300+((octets+2)*8000+600)/1200;
    xSemaphoreGive(lock);
}
static void check17(const Route *r,unsigned key,unsigned t){
    for(unsigned i=0;i+1<r->used;i++){
        if(!ax_equal(r->path+i*7,cfg.call))continue;
        char via[10];call_text(via,r->path+7*(i+1));
        if(!strcmp(via,cfg.call)||!strncmp(via,"WIDE",4)||!strcmp(via,"TCPIP")||!strcmp(via,"TCPXX"))return;
        xSemaphoreTake(lock,portMAX_DELAY);
        for(unsigned j=0;j<64;j++)if(echo17(pending17+j,key,t,i)){
            confirmed17++;mark18(ids18[j],via);
            for(unsigned k=0;k<16;k++)if(!relays17[k].n||!strcmp(via,relays17[k].call)){
                strcpy(relays17[k].call,via);relays17[k].n++;break;
            }
            break;
        }
        xSemaphoreGive(lock);return;
    }
}
static Hour17 availability17[168];
typedef struct {unsigned t,code,duration;} Event17;
static Event17 events17[50];
static unsigned nevent17,down17[4];
static atomic_bool tcp17,safe17;
static atomic_uint probe17,probeFail17;
void probe_result17(bool ok){probe17=now()+1;if(!ok)probeFail17++;}
static void event17(unsigned code,unsigned duration){
    events17[nevent17++%50]=(Event17){now(),code,duration};
}
static void sample17(unsigned t,unsigned flags){
    static unsigned old,started,failures;
    xSemaphoreTake(lock,portMAX_DELAY);
    tick17(availability17,t,flags);
    if(!started){event17(12,esp_reset_reason());started=1;}
    for(unsigned i=0;i<6;i++){
        unsigned bit=1u<<i;
        if(!((flags^old)&bit))continue;
        unsigned length=0;
        if(i<4){
            if(flags&bit)length=t-down17[i];else down17[i]=t;
        }
        event17(i*2+!!(flags&bit),length);
    }
    if(failures!=probeFail17){failures=probeFail17;event17(13,0);}
    old=flags;
    xSemaphoreGive(lock);
}
// Independent, opt-in reachability check. No traffic is sent without a web request.
static atomic_bool monitor17,checking17;
static atomic_int wan17;
static void check_wan17(void *arg){
    int prev=0;
    while(monitor17){
        int result=-1;
        if(ip){
            struct sockaddr_in dst={.sin_family=AF_INET,.sin_port=htons(443),.sin_addr.s_addr=htonl(0x01010101)};
            int fd=socket(AF_INET,SOCK_STREAM,0);
            if(fd>=0){
                struct timeval tv={.tv_sec=4};
                setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof tv);
                if(!connect(fd,(struct sockaddr*)&dst,sizeof dst))result=1;
                close(fd);
            }
        }
        if(!monitor17)break;
        wan17=result;
        if(prev!=result){
            xSemaphoreTake(lock,portMAX_DELAY);event17(result>0?15:14,0);xSemaphoreGive(lock);
            prev=result;
        }
        for(int i=0;i<120&&monitor17;i++)vTaskDelay(pdMS_TO_TICKS(1000));
    }
    wan17=0;checking17=false;vTaskDelete(NULL);
}
static void ops_json17(cJSON *j){
    cJSON_AddNumberToObject(j,"wan",wan17);
    cJSON_AddBoolToObject(j,"watchWan",monitor17);
    cJSON_AddBoolToObject(j,"tcp",tcp17);
    cJSON_AddBoolToObject(j,"verified",online);
    cJSON_AddBoolToObject(j,"safe",safe17);
    cJSON_AddNumberToObject(j,"probe",probe17);
    cJSON_AddNumberToObject(j,"probeFail",probeFail17);
    cJSON *peers=cJSON_AddObjectToObject(j,"relays");
    // Compact numeric rows avoid one cJSON object per event and field.
    char log[1700];unsigned pos=0,day[5],week[5];
    log[pos++]='[';
    xSemaphoreTake(lock,portMAX_DELAY);
    unsigned t=now();
    for(unsigned i=0;i<nevent17&&i<50;i++){
        Event17 e=events17[(nevent17-1-i)%50];
        pos+=snprintf(log+pos,sizeof log-pos,"%s[%u,%u,%u]",i?",":"",t-e.t,e.code,e.duration);
    }
    summary17(availability17,t,24,day);summary17(availability17,t,168,week);
    cJSON_AddNumberToObject(j,"echoes",confirmed17);
    cJSON_AddNumberToObject(j,"airMs",(double)airtime17);
    for(int i=0;i<16&&relays17[i].n;i++)cJSON_AddNumberToObject(peers,relays17[i].call,relays17[i].n);
    cJSON *outages=cJSON_AddArrayToObject(j,"outages");
    unsigned mask=(usb_state==1)|((!!ip)<<1)|(tcp17<<2)|(online<<3);
    for(int i=0;i<4;i++)cJSON_AddItemToArray(outages,cJSON_CreateNumber(mask&(1u<<i)?0:t-down17[i]));
    xSemaphoreGive(lock);
    log[pos++]=']';log[pos]=0;
    cJSON_AddRawToObject(j,"events",log);
    for(int n=0;n<2;n++){
        cJSON *a=cJSON_AddArrayToObject(j,n?"week":"day");
        for(int i=0;i<5;i++)cJSON_AddItemToArray(a,cJSON_CreateNumber(n?week[i]:day[i]));
    }
}
