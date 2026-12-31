#include "driver/temperature_sensor.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_heap_caps.h"

static temperature_sensor_handle_t die;
static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t cal;
static atomic_int mv,die10;
static atomic_uint distinct;
static struct {char src[10];unsigned last;} heard[128];
static void track_source(const char *line){
    const char *end=strchr(line,'>');
    if(!end||end-line>9)return;
    char call[10]={0};
    memcpy(call,line,end-line);
    xSemaphoreTake(lock,portMAX_DELAY);
    unsigned slot=0;
    for(unsigned i=0;i<128;i++){
        if(!strcmp(heard[i].src,call)){slot=i;break;}
        if(heard[i].last<heard[slot].last)slot=i;
    }
    strcpy(heard[slot].src,call);
    heard[slot].last=now()+1;
    xSemaphoreGive(lock);
}
static void init_sensors(void){
    temperature_sensor_config_t tc=TEMPERATURE_SENSOR_CONFIG_DEFAULT(10,80);
    if(temperature_sensor_install(&tc,&die)==ESP_OK&&temperature_sensor_enable(die)!=ESP_OK)die=NULL;
#ifndef OK5TVR_OTG_BOARD
    if(!cfg.voltage)return;
#endif
    adc_oneshot_unit_init_cfg_t unit={.unit_id=ADC_UNIT_1};
    adc_oneshot_chan_cfg_t pin={.atten=ADC_ATTEN_DB_12,.bitwidth=ADC_BITWIDTH_DEFAULT};
    adc_cali_curve_fitting_config_t cf={.unit_id=ADC_UNIT_1,.chan=ADC_CHANNEL_0,.atten=ADC_ATTEN_DB_12,.bitwidth=ADC_BITWIDTH_DEFAULT};
    if(adc_oneshot_new_unit(&unit,&adc)!=ESP_OK||
       adc_oneshot_config_channel(adc,ADC_CHANNEL_0,&pin)!=ESP_OK||
       adc_cali_create_scheme_curve_fitting(&cf,&cal)!=ESP_OK)cal=NULL;
}
static void read_sensors(void){
    float temp;
    die10=die&&temperature_sensor_get_celsius(die,&temp)==ESP_OK&&temp>=10&&temp<=80?(int)(temp*10+.5f):0;
    int sum=0,count=0,value;
    if(cal)for(int i=0;i<32;i++){
        int raw;
        if(adc_oneshot_read(adc,ADC_CHANNEL_0,&raw)==ESP_OK){count++;sum+=raw;}
    }
#ifdef OK5TVR_OTG_BOARD
    const int ratio=37; // 270k / 100k
#else
    const int ratio=30; // 20k / 10k
#endif
    mv=count&&adc_cali_raw_to_voltage(cal,sum/count,&value)==ESP_OK&&value>=100&&value<3000?value*ratio/10:0;
    unsigned n=0;
    xSemaphoreTake(lock,portMAX_DELAY);
    unsigned t=now()+1;
    for(unsigned i=0;i<128;i++)if(heard[i].last&&t-heard[i].last<1800)n++;
    xSemaphoreGive(lock);
    distinct=n;
}
#define SAMPLES 120
typedef struct {unsigned at,rx,tx,is,heap;int dbm,c10,volts,unique;} Point;
static Point points[SAMPLES];
static unsigned head_metric;
static void capture_metrics(unsigned rx){
    static unsigned old[3];
    unsigned curr[]={rx,txok,sent};
    wifi_ap_record_t ap;
    Point p={now(),rx-old[0],curr[1]-old[1],curr[2]-old[2],
        heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)/1024,
        esp_wifi_sta_get_ap_info(&ap)==ESP_OK?ap.rssi:0,die10,mv,distinct};
    memcpy(old,curr,sizeof old);
    xSemaphoreTake(lock,portMAX_DELAY);
    points[head_metric++%SAMPLES]=p;
    xSemaphoreGive(lock);
}
static esp_err_t metrics_json(httpd_req_t *r){
    char *b=malloc(SAMPLES*112+4);
    if(!b)return httpd_resp_send_500(r);
    int pos=1;b[0]='[';
    xSemaphoreTake(lock,portMAX_DELAY);
    unsigned start=head_metric>SAMPLES?head_metric-SAMPLES:0;
    for(unsigned i=start;i<head_metric;i++){
        Point p=points[i%SAMPLES];
        pos+=sprintf(b+pos,"%s[%u,%u,%u,%u,%u,%d,%d,%d,%d]",i==start?"":",",p.at,p.rx,p.tx,p.is,p.heap,p.dbm,p.c10,p.volts,p.unique);
    }
    xSemaphoreGive(lock);
    b[pos++]=']';
    httpd_resp_set_type(r,"application/json");
    esp_err_t result=httpd_resp_send(r,b,pos);free(b);return result;
}
