// OpenUV APRS KISS (runestone74). Only the configured peer may carry traffic.
// NimBLE callbacks handle discovery and queue fragments. The radio task owns KISS.
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/ble_hs_adv.h"
#include "host/ble_gap.h"
#include "host/ble_gatt.h"
#include "esp_timer.h"
#include "cJSON.h"
#include "freertos/queue.h"
#define UV_UUID(n) BLE_UUID128_INIT(0xbb,0x68,0x1f,0x96,0xb0,0x01,0x49,0xae,0xc9,0x46,0x2a,0xba,n,0,0,0)
static const ble_uuid128_t svc16=UV_UUID(1),write16=UV_UUID(2),read16=UV_UUID(3);
typedef struct {uint8_t len,b[20];} Chunk16;
static QueueHandle_t fragments;
enum { IDLE16, SCAN16, CONNECT16, DISC16, WAIT16, LIVE16, FAIL16 };
static atomic_int phase16,handle16=-1;
static atomic_bool synced16;
static uint8_t own16;
static uint16_t start16,end16,out16,in16;
static char peers16[8][18];
static atomic_uint found16;
static int gap16(struct ble_gap_event*,void*);
static void scan_list16(cJSON *j){
    cJSON *a=cJSON_AddArrayToObject(j,"peers");
    unsigned n=found16;
    for(unsigned i=0;i<n;i++)cJSON_AddItemToArray(a,cJSON_CreateString(peers16[i]));
}
static void sync16(void){synced16=ble_hs_id_infer_auto(0,&own16)==0;}
static void task16(void *arg){nimble_port_run();nimble_port_freertos_deinit();}
static int subscribed16(uint16_t h,const struct ble_gatt_error *e,struct ble_gatt_attr *a,void *arg){
    if(handle16==h&&phase16==DISC16)phase16=e->status?FAIL16:WAIT16;
    return 0;
}
static int dated16(uint16_t h,const struct ble_gatt_error *e,struct ble_gatt_attr *a,void *arg){
    uint8_t notify[]={1,0};
    if(handle16==h&&phase16==DISC16&&(e->status||
        ble_gattc_write_flat(h,in16+1,notify,2,subscribed16,NULL)))phase16=FAIL16;
    return 0;
}
static int chars16(uint16_t h,const struct ble_gatt_error *e,const struct ble_gatt_chr *c,void *arg){
    if(handle16!=h||phase16!=DISC16)return 0;
    if(!e->status){
        if(!ble_uuid_cmp(&c->uuid.u,&write16.u)&&(c->properties&0x0c)==0x0c)out16=c->val_handle;
        if(!ble_uuid_cmp(&c->uuid.u,&read16.u)&&(c->properties&0x10))in16=c->val_handle;
    }else{
        // In this app the notification descriptor immediately follows RX.
        uint8_t age[]={192,6,'A','G','E',192};
        if(e->status!=BLE_HS_EDONE||!out16||!in16||in16>=end16||
           ble_gattc_write_flat(h,out16,age,sizeof age,dated16,NULL))phase16=FAIL16;
    }
    return 0;
}
static int service16(uint16_t h,const struct ble_gatt_error *e,const struct ble_gatt_svc *s,void *arg){
    if(handle16!=h||phase16!=DISC16)return 0;
    if(!e->status){start16=s->start_handle;end16=s->end_handle;}
    else if(e->status!=BLE_HS_EDONE||!start16||
            ble_gattc_disc_all_chrs(h,start16,end16,chars16,NULL))phase16=FAIL16;
    return 0;
}
static int gap16(struct ble_gap_event *ev,void *arg){
    switch(ev->type){
    case BLE_GAP_EVENT_DISC:{
        if(phase16!=SCAN16)break;
        const uint8_t *v=ev->disc.addr.val;
        char addr[18];
        snprintf(addr,sizeof addr,"%02X:%02X:%02X:%02X:%02X:%02X",v[5],v[4],v[3],v[2],v[1],v[0]);
        struct ble_hs_adv_fields f={0};
        bool match=!strcmp(addr,link16.peer);
        if(!match){
            if(ble_hs_adv_parse_fields(&f,ev->disc.data,ev->disc.length_data))break;
            bool kiss=f.name_len==8&&f.name&&!memcmp(f.name,"UV5RKISS",8);
            for(unsigned i=0;i<f.num_uuids128;i++)if(!ble_uuid_cmp(&f.uuids128[i].u,&svc16.u))kiss=true;
            if(!kiss)break;
        }
        unsigned n=found16,i=0;
        while(i<n&&strcmp(peers16[i],addr))i++;
        if(i==n&&n<8){strcpy(peers16[n],addr);found16=n+1;}
        if(!match)break;
        ble_addr_t target=ev->disc.addr;
        phase16=CONNECT16;
        if(ble_gap_disc_cancel()||ble_gap_connect(own16,&target,10000,NULL,gap16,NULL))phase16=FAIL16;
        break;
    }
    case BLE_GAP_EVENT_DISC_COMPLETE:
        if(phase16==SCAN16)phase16=IDLE16;
        break;
    case BLE_GAP_EVENT_CONNECT:
        if(ev->connect.status){phase16=FAIL16;break;}
        handle16=ev->connect.conn_handle;
        if(phase16!=CONNECT16){phase16=FAIL16;break;}
        phase16=DISC16;start16=end16=in16=out16=0;
        if(ble_gattc_disc_svc_by_uuid(handle16,&svc16.u,service16,NULL))phase16=FAIL16;
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        handle16=-1;phase16=FAIL16;break;
    case BLE_GAP_EVENT_NOTIFY_RX:{
        if(ev->notify_rx.conn_handle!=handle16||ev->notify_rx.attr_handle!=in16)break;
        Chunk16 c={0};
        unsigned n=OS_MBUF_PKTLEN(ev->notify_rx.om);
        c.len=n;
        if(n>20||os_mbuf_copydata(ev->notify_rx.om,0,n,c.b)||xQueueSend(fragments,&c,0)!=pdTRUE)
            phase16=FAIL16;
        break;
    }
    }
    return 0;
}
static esp_err_t send_ble16(const uint8_t *b,unsigned n){
    while(n){
        unsigned amount=n>20?20:n;
        if(phase16!=LIVE16||ble_gattc_write_no_rsp_flat(handle16,out16,b,amount)){
            phase16=FAIL16;return ESP_FAIL;
        }
        b+=amount;n-=amount;
        vTaskDelay(pdMS_TO_TICKS(40));
    }
    return ESP_OK;
}
static void ble_loop16(void){
    fragments=xQueueCreate(96,sizeof(Chunk16));
    if(!fragments||nimble_port_init()!=ESP_OK){usb_state=-1;usb_error();return;}
    ble_hs_cfg.sync_cb=sync16;
    nimble_port_freertos_init(task16);
    bool enabled=true;
    int64_t deadline=0,next=0;
    for(;;){
        host_alive();radio_alive();
        vTaskDelay(pdMS_TO_TICKS(20));
        int64_t t=esp_timer_get_time();
        bool manual=port_cycle();
        if(manual||usb_retry()||(phase16!=IDLE16&&phase16!=LIVE16&&t>deadline))phase16=FAIL16;
        if(phase16==FAIL16){
            usb_state=0;purge_tx();
            if(ble_gap_disc_active())ble_gap_disc_cancel();
            if(ble_gap_conn_active())ble_gap_conn_cancel();
            if(handle16>=0){
                ble_gap_terminate(handle16,BLE_ERR_REM_USER_CONN_TERM);
                vTaskDelay(pdMS_TO_TICKS(300));
                if(handle16>=0)continue;
            }
            if(!manual)usb_error();
            usb_retry();
            enabled=manual||link16.reconnect;
            phase16=IDLE16;next=t+1500000;
        }
        if(synced16&&enabled&&phase16==IDLE16&&t>=next){
            struct ble_gap_disc_params params={.itvl=160,.window=48,.filter_duplicates=1};
            xQueueReset(fragments);parser=(Kiss){0};waiting16=true;
            phase16=SCAN16;deadline=t+45000000;next=t+12500000;
            if(ble_gap_disc(own16,10000,&params,gap16,NULL))phase16=FAIL16;
        }
        if(phase16==WAIT16||phase16==LIVE16){
            Chunk16 c;
            for(int i=0;i<32&&xQueueReceive(fragments,&c,0)==pdTRUE;i++){
                for(unsigned j=0;j<c.len;j++)feed(&parser,c.b[j]);
                bad16=parser.errors;
                if(!waiting16&&phase16==WAIT16){
                    phase16=LIVE16;usb_state=1;usb_ready();
                }
            }
            if(phase16==LIVE16)pump_tx(NULL);
        }
    }
}
