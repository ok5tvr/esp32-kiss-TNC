#include "driver/uart.h"
#include "gps18.h"
#ifdef OK5TVR_OTG_BOARD
#define RX18 47
#else
#define RX18 4
#endif
static Fix18 gps18;
static Gga18 extra18;
static bool running18;
static Fix18 fix18(void){
    xSemaphoreTake(lock,portMAX_DELAY);
    Fix18 f=gps18;
    xSemaphoreGive(lock);
    return f;
}
static void gps_task18(void *unused){
    char s[120],buf[128];
    unsigned n=0;
    Fix18 f={0};
    Gga18 g={0};
    for(;;){
        int len=uart_read_bytes(UART_NUM_1,buf,sizeof buf,pdMS_TO_TICKS(200));
        for(int i=0;i<len;i++){
            char c=buf[i];
            if(c=='$')n=0;
            if(c=='\r'||c=='\n'){
                s[n]=0;n=0;
                if(strlen(s)>=6&&!strncmp(s+3,"GGA",3)){
                    if(gga18(s,now(),&g)){
                        xSemaphoreTake(lock,portMAX_DELAY);extra18=g;xSemaphoreGive(lock);
                    }
                }else if(rmc18(s,now(),&f)){
                    xSemaphoreTake(lock,portMAX_DELAY);gps18=f;xSemaphoreGive(lock);
                }
            }else if(n<sizeof s-1)s[n++]=c;
        }
    }
}
static void gps_init18(void){
    if(!cfg.gps)return;
    uart_config_t u={.baud_rate=cfg.gbaud,.data_bits=UART_DATA_8_BITS,
      .parity=UART_PARITY_DISABLE,.stop_bits=UART_STOP_BITS_1,.source_clk=UART_SCLK_DEFAULT};
    if(uart_param_config(UART_NUM_1,&u)==ESP_OK&&
       uart_set_pin(UART_NUM_1,-1,RX18,-1,-1)==ESP_OK&&
       uart_driver_install(UART_NUM_1,1024,0,0,NULL,0)==ESP_OK)
        running18=xTaskCreate(gps_task18,"gps",4096,NULL,3,NULL)==pdPASS;
}
static unsigned sent18;
static double heading18=-1;
static bool track18(bool manual){
    static atomic_uint retry;
    unsigned t=now();
    if(!manual&&t<retry)return false;
    Fix18 f=fix18();
    if(!fresh18(f,t))return false;
    unsigned age=manual?0:t+1-sent18;
    if(!manual&&sent18&&!(cfg.gps==2?smart18(f,heading18,age):age>=cfg.minutes*60u))return false;
    char ext[80],info[120];
    if(f.course>=0)snprintf(ext,sizeof ext,"%03u/%03u%s",(unsigned)lround(f.course)?(unsigned)lround(f.course):360,(unsigned)lround(f.speed/1.852),cfg.comment);
    else strcpy(ext,cfg.comment);
    beacon_info(info,sizeof info,f.lat,f.lon,cfg.sym,ext);
    Job j={.priority=Q_BCN,.rxid=f.stamp,.key=(unsigned)lround((f.course+1)*100)};
    retry=t+16;
    return originate_path(&j.tx,cfg.call,info,cfg.gpath)&&submit(&j,"GPS");
}
static void gps_status18(cJSON *j){
    Fix18 f=fix18();
    xSemaphoreTake(lock,portMAX_DELAY);
    Gga18 g=extra18;
    xSemaphoreGive(lock);
    unsigned t=now();
    if(recent_gga18(g,t)){
        if(g.sats>=0)cJSON_AddNumberToObject(j,"sat18",g.sats);
        if(fresh18(f,t)&&isfinite(g.altitude))cJSON_AddNumberToObject(j,"alt18",g.altitude);
    }
    cJSON_AddNumberToObject(j,"gpath",cfg.gpath);
    cJSON_AddNumberToObject(j,"gps",cfg.gps);
    cJSON_AddNumberToObject(j,"gbaud",cfg.gbaud);
    cJSON_AddNumberToObject(j,"pin18",RX18);
    cJSON_AddBoolToObject(j,"uart18",running18);
    cJSON_AddBoolToObject(j,"fix18",fresh18(f,now()));
    cJSON_AddNumberToObject(j,"lat18",f.lat);
    cJSON_AddNumberToObject(j,"lon18",f.lon);
    cJSON_AddNumberToObject(j,"km18",f.speed);
    cJSON_AddNumberToObject(j,"course18",f.course);
}
