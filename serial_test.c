#include <stdint.h>
#include <stdio.h>
#include <assert.h>
typedef void *cdc_acm_dev_hdl_t;
typedef int esp_err_t;
enum {ESP_OK=0,ESP_ERR_NOT_SUPPORTED=-1};
static unsigned requests,baud_seen,fail_at;
static int cdc_acm_host_send_custom_request(void *dev,uint8_t type,uint8_t cmd,uint16_t value,
    uint16_t index,uint16_t len,uint8_t *data){
    if(++requests==fail_at)return -2;
    if(type&128){assert(len>0);data[0]=0x30;}
    else if(cmd==0x20||cmd==0x1e){
        assert(len==4||(len==7&&data[4]==0&&data[5]==0&&data[6]==8));
        baud_seen=data[0]+256u*data[1]+65536u*data[2];
    }else if(cmd==0x9a&&value==0x1312){
        unsigned rate=(index&3)==2?750000:6000000;
        baud_seen=rate/(256-(index>>8));
    }
    return ESP_OK;
}
#include "main/serial.inc"
int main(void){
    unsigned speeds[]={9600,19200,38400,57600,115200};
    for(unsigned i=1;i<sizeof adapters/sizeof adapters[0];i++){
        for(unsigned j=0;j<5;j++){
            requests=baud_seen=fail_at=0;
            assert(serial_setup(NULL,i,speeds[j])==ESP_OK);
            assert(baud_seen>speeds[j]*98/100&&baud_seen<speeds[j]*102/100);
            unsigned count=requests;
            for(fail_at=1;fail_at<=count;fail_at++){
                requests=0;
                assert(serial_setup(NULL,i,speeds[j])==-2&&requests==fail_at);
            }
        }
    }
    puts("PASS: serial adapter setup, baud and request failures (mock)");
}
