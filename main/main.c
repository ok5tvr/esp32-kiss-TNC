#include <stdatomic.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
extern atomic_int usb_state;
void host_alive(void),radio_alive(void),usb_ready(void),usb_error(void);
bool usb_retry(void),port_cycle(void),probe_due(void);
void network_start(void);
#include "link.h"
#include "qth17.h"
void probe_result17(bool ok);
extern const Link *link_config16(void);
static Link link16;
static atomic_bool diag16,pong17,extended17;
static atomic_uint filtered16,bad16,found_usb16;
static atomic_int profile16;
static void route16(uint8_t *,size_t);
void radio_frame(const uint8_t*,size_t,bool,int);
#include "kiss.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "esp_intr_alloc.h"
#include "usb/usb_host.h"
#include "usb/cdc_acm_host.h"

#define RADIO_VID 0x36b7
#define RADIO_PID 0xffff
#define INTERFACE 0
static SemaphoreHandle_t gone;
static Kiss parser;
static unsigned received;
static unsigned connections;

static void service(void *arg){
    for(;;){
        uint32_t flags;
        host_alive();
        esp_err_t e=usb_host_lib_handle_events(pdMS_TO_TICKS(1000),&flags);
        if(e!=ESP_OK&&e!=ESP_ERR_TIMEOUT)vTaskDelay(pdMS_TO_TICKS(100));
    }
}
static void inspect(usb_device_handle_t dev){
    const usb_device_desc_t *d;
    const usb_config_desc_t *c;
    if(usb_host_get_device_descriptor(dev,&d)==ESP_OK){
        found_usb16=((unsigned)d->idVendor<<16)|d->idProduct;
        printf("USB VID=%04X PID=%04X class=%02X\n",d->idVendor,d->idProduct,d->bDeviceClass);
    }
    if(usb_host_get_active_config_descriptor(dev,&c)!=ESP_OK)return;
    const uint8_t *p=(const uint8_t*)c;
    for(int i=0;i+2<=c->wTotalLength && p[i]>=2 && i+p[i]<=c->wTotalLength;i+=p[i]){
        const uint8_t *s=p+i;
        if(s[1]==4 && s[0]>=9)printf("IF %u alt=%u class=%02X sub=%02X proto=%02X\n",s[2],s[3],s[5],s[6],s[7]);
        if(s[1]==5 && s[0]>=7)printf("  EP %02X type=%u\n",s[2],s[3]&3);
    }
}
static bool rx(const uint8_t *p,size_t n,void *arg){
    printf("RX %u bytes:",(unsigned)n);
    for(size_t i=0;i<n&&i<32;i++)printf(" %02X",p[i]);
    puts(n>32?" ...":"");
    for(size_t i=0;i<n;i++)feed(&parser,p[i]);
    bad16=parser.errors;received+=n;
    printf("bytes=%u frames=%u data=%u errors=%u tests=%u\n",
           received,parser.frames,parser.data_frames,parser.errors,parser.tests);
    return true;
}
static void event(const cdc_acm_host_dev_event_data_t *e,void *arg){
    if(e->type==CDC_ACM_HOST_DEVICE_DISCONNECTED)xSemaphoreGive(gone);
    else if(e->type==CDC_ACM_HOST_ERROR)usb_error();
    else printf("CDC event=%d\n",(int)e->type);
}
#ifdef OK5TVR_OTG_BOARD
static void output(gpio_num_t pin,int value){
    ESP_ERROR_CHECK(gpio_set_direction(pin,GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_level(pin,value));
}
#endif
void pump_tx(cdc_acm_dev_hdl_t);
void purge_tx(void);
#include "serial.inc"
#include "cJSON.h"
static void route16(uint8_t *p,size_t n){
    if(link16.mode==MINI_CABLE){
        if(soft_reply(p,n)){diag16=true;return;}
        if(usb_state!=1){filtered16++;return;}
    }
    if(link16.mode==FUSION&&n==3&&p[0]==6&&p[1]=='R'&&p[2]=='!'){
        pong17=true;extended17=true;return;
    }
    int dbm=link16.mode==FUSION?unpack17(&p,&n):0;
    if(dbm)extended17=true;
    if(!live_packet(p,n,link16.kport)){filtered16++;return;}
    radio_frame(p,n,link16.mode==FUSION&&fusion_test(p,n),dbm);
}
esp_err_t send_link16(cdc_acm_dev_hdl_t dev,uint8_t *buf,unsigned len,unsigned cap){
    if(!set_port(buf,&len,cap,link16.kport))return ESP_ERR_INVALID_ARG;
    return cdc_acm_host_data_tx_blocking(dev,buf,len,1500);
}
void link_stats16(cJSON *j){
    cJSON_AddBoolToObject(j,"extended",extended17);
    unsigned id=found_usb16;
    char pair[12];
    snprintf(pair,sizeof pair,"%04X:%04X",id>>16,id&65535);
    cJSON_AddStringToObject(j,"vidpid",id?pair:"-");
    int profile=profile16;
    cJSON_AddStringToObject(j,"adapter",profile?adapters[profile-1].name:"-");
    cJSON_AddNumberToObject(j,"filtered",filtered16);
    cJSON_AddNumberToObject(j,"parseErrors",bad16);
}
// Do not arm a bare USB adapter. Verify the app even on a quiet channel.
static esp_err_t verify16(cdc_acm_dev_hdl_t dev){
    uint8_t request[]={192,6,'D',192};
    diag16=false;
    esp_err_t e=cdc_acm_host_data_tx_blocking(dev,request,4,700);
    if(e!=ESP_OK)return e;
    for(unsigned i=0;i<35&&!diag16;i++)vTaskDelay(pdMS_TO_TICKS(100));
    request[2]='d';
    e=cdc_acm_host_data_tx_blocking(dev,request,4,700);
    return diag16?e:ESP_ERR_TIMEOUT;
}
static esp_err_t ping17(cdc_acm_dev_hdl_t dev){
    uint8_t req[]={192,6,'R','?',192};
    pong17=false;
    for(int tries=0;tries<2;tries++){
        esp_err_t err=cdc_acm_host_data_tx_blocking(dev,req,sizeof req,700);
        if(err!=ESP_OK)return err;
        for(int i=0;i<30&&!pong17;i++)vTaskDelay(pdMS_TO_TICKS(100));
        if(pong17)return ESP_OK;
    }
    return ESP_ERR_TIMEOUT;
}
void app_main(void){
    network_start();
    link16=*link_config16();
    puts("OK5TVR S3 KISS v0.18.4");
#ifdef OK5TVR_OTG_BOARD
    puts("Espressif USB-OTG: USB_DEV supply");
    output(GPIO_NUM_17,0);output(GPIO_NUM_13,0);
    output(GPIO_NUM_18,1);output(GPIO_NUM_12,1);
#else
    puts("DevKit: external protected VBUS required");
#endif
    gone=xSemaphoreCreateBinary();
    ESP_ERROR_CHECK(gone?ESP_OK:ESP_ERR_NO_MEM);
    usb_host_config_t h={.intr_flags=ESP_INTR_FLAG_LEVEL1};
    ESP_ERROR_CHECK(usb_host_install(&h));
    ESP_ERROR_CHECK(xTaskCreate(service,"usb",4096,NULL,5,NULL)==pdPASS?ESP_OK:ESP_ERR_NO_MEM);
    cdc_acm_host_driver_config_t driver={
        .driver_task_stack_size=10240,.driver_task_priority=4,
        .xCoreID=0,.new_dev_cb=inspect};
    ESP_ERROR_CHECK(cdc_acm_host_install(&driver));
#ifdef OK5TVR_OTG_BOARD
    output(GPIO_NUM_17,1);
#endif
    cdc_acm_host_device_config_t cfg={
        .connection_timeout_ms=5000,.in_buffer_size=512,.out_buffer_size=768,
        .event_cb=event,.data_cb=rx};
    bool enabled=true;
    unsigned idx=0;
    if(link16.mode!=FUSION)cfg.connection_timeout_ms=550;
    for(;;){
        radio_alive();
        if(port_cycle()){
            enabled=true;
            usb_host_lib_set_root_port_power(false);vTaskDelay(pdMS_TO_TICKS(800));
            usb_host_lib_set_root_port_power(true);
        }
        if(!enabled){vTaskDelay(pdMS_TO_TICKS(250));continue;}
        if(link16.mode==FUSION)puts("Waiting for Quansheng 36B7:FFFF (CDC IF0)...");
        else if(++idx>=sizeof adapters/sizeof adapters[0])idx=1;
        cdc_acm_dev_hdl_t dev=NULL;
        esp_err_t err=cdc_acm_host_open(adapters[idx].vid,adapters[idx].pid,INTERFACE,&cfg,&dev);
        if(err!=ESP_OK){
            if(idx){vTaskDelay(pdMS_TO_TICKS(40));continue;}
            printf("OPEN: %s\n",esp_err_to_name(err));
            vTaskDelay(pdMS_TO_TICKS(1000));continue;
        }
        printf("CDC OPEN OK session=%u\n",++connections);
        // Fusion checks dtr_enable before serial_write. TX requires explicit web opt-in.
        profile16=idx+1;
        err=idx?serial_setup(dev,idx,link16.baud):cdc_acm_host_set_control_line_state(dev,true,false);
        if(err==ESP_OK&&link16.mode==MINI_CABLE)err=verify16(dev);
        if(idx)printf("%s %u 8N1: %s\n",adapters[idx].name,link16.baud,esp_err_to_name(err));
        else
        printf("DTR ON, RTS OFF: %s\n",esp_err_to_name(err));
        if(err==ESP_OK){
            if(!idx){
                uint8_t detect[]={192,6,'R','?',192};
                cdc_acm_host_data_tx_blocking(dev,detect,sizeof detect,700);
            }
            usb_state=1;usb_ready();
            if(!idx)puts("Press 2 in KISS TNC for USB RX test");
            while(!xSemaphoreTake(gone,pdMS_TO_TICKS(100))&&!usb_retry()){
                radio_alive();
                if(probe_due()){
                    if(!idx)err=cdc_acm_host_set_control_line_state(dev,true,false);
                    else if(link16.mode==MINI_CABLE)err=verify16(dev);
                    if(!idx&&extended17&&err==ESP_OK)err=ping17(dev);
                    if(!idx||link16.mode==MINI_CABLE)probe_result17(err==ESP_OK);
                    if(err!=ESP_OK){usb_error();break;}
                }
                pump_tx(dev);
            }
        }else{
            usb_state=-1;
            usb_error();usb_retry();
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
        enabled=link16.reconnect;profile16=0;usb_state=0;
        purge_tx();
        printf("Disconnected: %s\n",esp_err_to_name(cdc_acm_host_close(dev)));
        xSemaphoreTake(gone,0);
        printf("Session end bytes=%u frames=%u errors=%u tests=%u\n",
               received,parser.frames,parser.errors,parser.tests);
        extended17=false;parser=(Kiss){0};received=0;
    }
}
