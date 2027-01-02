// One GRB WS2812. Never block the USB callback or DIGI scheduler on LED timing.
#include "driver/rmt_tx.h"
#include "rgb.h"
static atomic_uint rgb_preview;
static TaskHandle_t rgb_task;
static rmt_channel_handle_t rgb_chan;
static rmt_encoder_handle_t rgb_encoder;
static atomic_bool rgb_ready;
static bool rgb_write(unsigned grb){
    rmt_symbol_word_t bits[24];
    for(int i=0;i<24;i++){
        unsigned high=grb&(1u<<(23-i))?8:4;
        bits[i]=(rmt_symbol_word_t){.level0=1,.duration0=high,.level1=0,.duration1=13-high};
    }
    rmt_transmit_config_t tx={0};
    return rmt_transmit(rgb_chan,rgb_encoder,bits,sizeof bits,&tx)==ESP_OK&&
           rmt_tx_wait_all_done(rgb_chan,-1)==ESP_OK;
}
static void rgb_worker(void *arg){
    uint32_t events=0;
    rgb_ready=true;
    while(rgb_write(0)){
        if(!xTaskNotifyWait(0,UINT32_MAX,&events,portMAX_DELAY))continue;
        vTaskDelay(pdMS_TO_TICKS(20));
        if(events&RGB_TEST){
            unsigned level=rgb_preview;
            for(unsigned color=RGB_RX;color<=RGB_DIGI;color<<=1){
                if(!rgb_write(rgb_grb(color,level)))goto failed;
                vTaskDelay(pdMS_TO_TICKS(500));
                if(!rgb_write(0))goto failed;
                vTaskDelay(pdMS_TO_TICKS(100));
            }
            rgb_preview=0;
        }
        if(events&(RGB_RX|RGB_TX|RGB_DIGI)){
            if(!rgb_write(rgb_grb(events,cfg.brightness)))break;
            vTaskDelay(pdMS_TO_TICKS((events&(RGB_TX|RGB_DIGI))?180:100));
        }
    }
failed:
    rgb_ready=false;
    for(;;)vTaskSuspend(NULL);
}
static void rgb_init(void){
    if(!cfg.rgb)return;
    rmt_tx_channel_config_t c={.gpio_num=cfg.rgb,.clk_src=RMT_CLK_SRC_DEFAULT,
        .resolution_hz=10000000,.mem_block_symbols=64,.trans_queue_depth=1};
    rmt_copy_encoder_config_t copy={0};
    if(rmt_new_tx_channel(&c,&rgb_chan)!=ESP_OK)return;
    if(rmt_new_copy_encoder(&copy,&rgb_encoder)==ESP_OK){
        if(rmt_enable(rgb_chan)==ESP_OK){
            if(xTaskCreate(rgb_worker,"rgb",3072,NULL,2,&rgb_task)==pdPASS){
                return;
            }
            rmt_disable(rgb_chan);
        }
        rmt_del_encoder(rgb_encoder);
    }
    rmt_del_channel(rgb_chan);
}
static void rgb_signal(unsigned event){
    if(rgb_ready)xTaskNotify(rgb_task,event,eSetBits);
}

static bool valid_brightness(double level){
    return level>=1&&level<=100&&level==(int)level;
}
static esp_err_t rgb_test(httpd_req_t *r,cJSON *j){
    double level=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"brightness"));
    if(!valid_brightness(level)||!rgb_ready||rgb_preview||
       cJSON_GetNumberValue(cJSON_GetObjectItem(j,"rgb"))!=cfg.rgb)
        return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"LED unavailable");
    rgb_preview=(unsigned)level;
    rgb_signal(RGB_TEST);
    return httpd_resp_sendstr(r,"OK");
}
