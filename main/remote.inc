#include "driver/gpio.h"
#include "esp_heap_caps.h"
// Optional external momentary RESET input, never a supply driven from a GPIO.
#ifndef QTH_RESET_GPIO
#define QTH_RESET_GPIO -1
#endif
static struct {unsigned total,reason[8];} boots;
static atomic_uint recovery_budget;
static atomic_bool trial,backup_active,watch_alarm;
static void remote_init(void){
    size_t n=sizeof boots;
    nvs_get_blob(nv,"boots",&boots,&n);
    boots.reason[boots.total++%8]=esp_reset_reason();
    nvs_set_blob(nv,"boots",&boots,sizeof boots);
    uint8_t count=0;
    uint8_t stop=0;nvs_get_u8(nv,"pause",&stop);paused=stop;
    nvs_get_u8(nv,"reboots",&count);recovery_budget=count;
    if(count>=2){safe17=true;paused=true;}
    nvs_commit(nv);
    esp_ota_img_states_t state;
    trial=esp_ota_get_state_partition(esp_ota_get_running_partition(),&state)==ESP_OK&&state==ESP_OTA_IMG_PENDING_VERIFY;
#if QTH_RESET_GPIO >= 0
    ESP_ERROR_CHECK(gpio_set_level(QTH_RESET_GPIO,0));
    ESP_ERROR_CHECK(gpio_set_direction(QTH_RESET_GPIO,GPIO_MODE_OUTPUT));
#endif
}
static void radio_reset(void){
#if QTH_RESET_GPIO >= 0
    gpio_set_level(QTH_RESET_GPIO,1);vTaskDelay(pdMS_TO_TICKS(700));gpio_set_level(QTH_RESET_GPIO,0);
#endif
}
void host_alive(void){beat_host=now();}
void radio_alive(void){beat_radio=now();}
void usb_ready(void){usb_runs++;beat_radio=now();}
void usb_error(void){usb_fail++;reopen=true;}
bool usb_retry(void){return !updating&&(reset_port||atomic_exchange(&reopen,false));}
bool port_cycle(void){
    if(updating||!atomic_exchange(&reset_port,false))return false;
    port_resets++;reopen=false;return true;
}
bool probe_due(void){
    static unsigned checked;
    unsigned stamp=last_rx,t=now();
    if(updating||t-checked<600||(stamp&&t+1-stamp<600))return false;
    checked=t;return true;
}
static void guard(void *arg){
    bool recover=cfg.tnc.reconnect;
    unsigned offline=0,stable=0,errors=usb_fail;
    for(;;){
        vTaskDelay(pdMS_TO_TICKS(1000));
        if(updating)continue;
        unsigned t=now();
        bool stuck=(int)(t-beat_radio)>35||(int)(t-beat_host)>35||(int)(t-beat_tele)>45;
        // A DNS or upstream outage must never reboot the RF path.
        watch_alarm=stuck||(cfg.enabled&&ip&&(int)(t-beat_net)>210);
        sample17(t,(usb_state==1)|((!!ip)<<1)|(tcp17<<2)|(online<<3)|(watch_alarm<<4)|(paused<<5));
        if(trial&&t>=30&&!stuck&&beat_host&&beat_radio&&beat_tele){
            if(esp_ota_mark_app_valid_cancel_rollback()==ESP_OK)trial=false;
        }
        if(usb_state==1&&!stuck){
            offline=0;
            if(++stable>=900){
                errors=usb_fail;
                if(!safe17&&recovery_budget&&nvs_set_u8(nv,"reboots",0)==ESP_OK&&nvs_commit(nv)==ESP_OK)recovery_budget=0;
            }
        }else{
            stable=0;if(recover)offline++;
            if(recover&&(offline==45||offline==150||offline%900==0))reset_port=true;
            if(offline==240&&recovery_budget<2)radio_reset();
        }
        if(recover&&usb_fail>errors+5){errors=usb_fail;reset_port=true;}
        if((stuck||offline>=360)&&recovery_budget<2){
            if(nvs_set_u8(nv,"reboots",recovery_budget+1)==ESP_OK&&nvs_commit(nv)==ESP_OK)esp_restart();
        }
    }
}
static esp_err_t control(httpd_req_t *r,const char *op){
    bool restart=false;
    if(updating||!op)return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Busy");
    if(!strcmp(op,"stop")||(!strcmp(op,"resume")&&cfg.tx)){
        bool stop=!strcmp(op,"stop");
        if(stop){paused=true;purge_tx();}
        if(nvs_set_u8(nv,"pause",stop)!=ESP_OK||nvs_commit(nv)!=ESP_OK)return httpd_resp_send_500(r);
        if(!stop&&safe17){
            if(nvs_set_u8(nv,"reboots",0)!=ESP_OK||nvs_commit(nv)!=ESP_OK)return httpd_resp_send_500(r);
            recovery_budget=0;safe17=false;
        }
        paused=stop;
    }
    else if(!strcmp(op,"wan")){
        if(monitor17)monitor17=false;
        else{
            if(atomic_exchange(&checking17,true))return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Busy");
            monitor17=true;
            if(xTaskCreate(check_wan17,"wan",4096,NULL,1,NULL)!=pdPASS){
                checking17=false;monitor17=false;return httpd_resp_send_500(r);
            }
        }
    }
    else if(!strcmp(op,"flush"))purge_tx();
    else if(!strcmp(op,"usb"))reset_port=true;
    else if(!strcmp(op,"radio")&&QTH_RESET_GPIO>=0){radio_reset();reset_port=true;}
    else if(!strcmp(op,"restart"))restart=true;
    else if(!strcmp(op,"rollback")){
        if(!esp_ota_check_rollback_is_possible())return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"No valid image");
        paused=true;purge_tx();
        httpd_resp_sendstr(r,"Rollback");
        esp_ota_mark_app_invalid_rollback_and_reboot();
        return ESP_FAIL;
    }else return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Action");
    httpd_resp_sendstr(r,"OK");
    if(restart){vTaskDelay(pdMS_TO_TICKS(500));esp_restart();}
    return ESP_OK;
}
static void diagnostics(cJSON *j){
#define NUM(k,v) cJSON_AddNumberToObject(j,k,v)
    NUM("gap",cfg.gap);NUM("limit",cfg.limit);cJSON_AddStringToObject(j,"backup",cfg.backup);
    NUM("lastRx",last_rx);NUM("lastDigi",last_digi);NUM("boots",boots.total);
    NUM("usbRuns",usb_runs);NUM("usbFail",usb_fail);NUM("resets",port_resets);
    NUM("wifiDrops",wifi_drops);NUM("budget",recovery_budget);
    NUM("freeRam",esp_get_free_heap_size());NUM("minRam",esp_get_minimum_free_heap_size());
    NUM("paused",paused);NUM("trial",trial);NUM("fault",watch_alarm);NUM("external",QTH_RESET_GPIO>=0);
    NUM("backupActive",backup_active);
    wifi_ap_record_t ap;
    if(esp_wifi_sta_get_ap_info(&ap)==ESP_OK)NUM("rssi",ap.rssi);
    cJSON *a=cJSON_AddArrayToObject(j,"reasons");
    for(unsigned i=0;i<8&&i<boots.total;i++)cJSON_AddItemToArray(a,cJSON_CreateNumber(boots.reason[(boots.total-1-i)%8]));
    xSemaphoreTake(lock,portMAX_DELAY);
    NUM("waiting",sched_tx.count);NUM("full",sched_tx.full);NUM("expired",sched_tx.expired);
    NUM("cancelled",sched_tx.cancelled);NUM("limited",sched_tx.limited);
    xSemaphoreGive(lock);
#undef NUM
}
