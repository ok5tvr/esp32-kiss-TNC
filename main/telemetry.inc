#include "telemetry.h"
#include "esp_heap_caps.h"
static atomic_uint accepted_rf,tele_rf,tele_is;
static atomic_bool request_sample;
static char sample[96];

static bool tele_send(bool rf,const char *s){
    if(updating)return false;
    if(rf)return send_info(s,"Telemetry");
    if(!online)return false;
    Frame f={.at=now(),.local19=true};
    snprintf(f.line,sizeof f.line,"%s>APRS,TCPIP*:%s\r\n",cfg.call,s);
    return xQueueSend(queue,&f,0)==pdTRUE;
}

static void tick22(void);
static void telemetry_task(void *arg){
    init_sensors();
    unsigned read_at=0,plot_at=0;
    unsigned next=60,seq=0,previous[3]={0},due[2]={75,75},part[2]={0};
    while(1){
        vTaskDelay(pdMS_TO_TICKS(1000));
        beat_tele=now();
        if(!updating)tick22();
        if(!updating)archive_poll();
        if(updating)continue;
        unsigned ts=now();
        if(ts>=read_at){read_sensors();read_at=ts+10;}
        if(ts>=plot_at){capture_metrics(accepted_rf);plot_at=ts+60;}
        if(!cfg.trf&&!cfg.tis)continue;
        char line[96]={0};
        if(ts>=next||atomic_exchange(&request_sample,false)){
            atomic_store(&request_sample,false);
            wifi_ap_record_t ap;
            unsigned strength=esp_wifi_sta_get_ap_info(&ap)==ESP_OK&&ap.rssi<0?(unsigned)-ap.rssi:0;
            unsigned counters[3]={accepted_rf,txok,sent};
            unsigned values[5]={0,0,0,heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)/1024,strength};
            for(int i=0;i<3;i++)values[i]=counters[i]-previous[i];
            bool flags[8]={usb_state==1,ip!=0,online,cfg.tx,cfg.w1,cfg.w2||cfg.wide,cfg.down,cfg.auto_bc};
            tele_data(line,seq,values,flags);
            int t=die10,v=mv;
            char extra[48];int k=snprintf(extra,sizeof extra," U%um N%u",ts/60,(unsigned)distinct);
            if(t)k+=snprintf(extra+k,sizeof extra-k," T%d.%dC",t/10,t%10);
            if(v)snprintf(extra+k,sizeof extra-k," V%d.%02d",v/1000,v/10%100);
            strncat(line,extra,sizeof line-strlen(line)-1);
            bool rf=cfg.trf&&tele_send(true,line);
            bool is=cfg.tis&&tele_send(false,line);
            if(rf||is){
                if(rf)tele_rf++;
                if(is)tele_is++;
                memcpy(previous,counters,sizeof previous);
                seq=(seq+1)%1000;
                xSemaphoreTake(lock,portMAX_DELAY);strcpy(sample,line);xSemaphoreGive(lock);
                record(rf?(is?"T RF+IS":"T RF"):"T IS",line);
                next=ts+cfg.tmin*60;
            }else{
                record("T","Offline / queue full");next=ts+60;
            }
        }
        // Spread the channel definitions over one minute per route.
        for(int i=0;i<2;i++){
            if(ts<due[i]||!(i?cfg.trf:cfg.tis))continue;
            tele_definition(line,cfg.call,part[i]);
            if(tele_send(i!=0,line)){
                part[i]=(part[i]+1)%4;
                due[i]=ts+(part[i]?15:43200);
            }else due[i]=ts+30;
        }
    }
}
