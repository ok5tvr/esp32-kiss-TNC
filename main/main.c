#include <stdatomic.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
extern atomic_int usb_state;
void host_alive(void),radio_alive(void),usb_ready(void),usb_error(void);
bool usb_retry(void),port_cycle(void),probe_due(void);
void network_start(void);
void radio_frame(const uint8_t*,size_t,bool);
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
    if(usb_host_get_device_descriptor(dev,&d)==ESP_OK)
        printf("USB VID=%04X PID=%04X class=%02X\n",d->idVendor,d->idProduct,d->bDeviceClass);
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
    received+=n;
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
void app_main(void){
    network_start();
    puts("OK5TVR S3 KISS v0.14");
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
    for(;;){
        radio_alive();
        if(port_cycle()){
            usb_host_lib_set_root_port_power(false);vTaskDelay(pdMS_TO_TICKS(800));
            usb_host_lib_set_root_port_power(true);
        }
        puts("Waiting for Quansheng 36B7:FFFF (CDC IF0)...");
        cdc_acm_dev_hdl_t dev=NULL;
        esp_err_t err=cdc_acm_host_open(RADIO_VID,RADIO_PID,INTERFACE,&cfg,&dev);
        if(err!=ESP_OK){
            printf("OPEN: %s\n",esp_err_to_name(err));
            vTaskDelay(pdMS_TO_TICKS(1000));continue;
        }
        printf("CDC OPEN OK session=%u\n",++connections);
        // Fusion checks dtr_enable before serial_write. TX requires explicit web opt-in.
        err=cdc_acm_host_set_control_line_state(dev,true,false);
        printf("DTR ON, RTS OFF: %s\n",esp_err_to_name(err));
        if(err==ESP_OK){
            usb_state=1;usb_ready();
            puts("Press 2 in KISS TNC for USB RX test");
            while(!xSemaphoreTake(gone,pdMS_TO_TICKS(100))&&!usb_retry()){
                radio_alive();
                if(probe_due()&&cdc_acm_host_set_control_line_state(dev,true,false)!=ESP_OK){usb_error();break;}
                pump_tx(dev);
            }
        }else{
            usb_state=-1;
            puts("DTR failed, retrying...");
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
        usb_state=0;
        purge_tx();
        printf("Disconnected: %s\n",esp_err_to_name(cdc_acm_host_close(dev)));
        xSemaphoreTake(gone,0);
        printf("Session end bytes=%u frames=%u errors=%u tests=%u\n",
               received,parser.frames,parser.errors,parser.tests);
        parser=(Kiss){0};received=0;
    }
}
