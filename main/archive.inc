#include "journal.h"
#include "esp_partition.h"
#include "esp_netif_sntp.h"
#include <time.h>
static const esp_partition_t *stats_part;
static Page15 staging;
static Sample15 pending[ST_N+24];
static unsigned pending_count,run_id,site_id,last_save;
static atomic_uint sequence15,origin15,ntp_at,lost15,bad15,saves15;
static atomic_int store_mode; // 1 partition, 2 legacy, 0 RAM, -1 unsafe, -2 I/O
static bool started_ntp;

static void clock_sync(struct timeval *tv){
    unsigned t=now();
    if(tv->tv_sec>=1704067200LL&&tv->tv_sec<4102444800LL){
        origin15=(unsigned)tv->tv_sec-t;ntp_at=t+1;
    }
}
static void clock_poll(void){
    if(!ip||started_ntp)return;
    static unsigned retry;
    if(now()<retry)return;
    retry=now()+60;
    esp_sntp_config_t sc=ESP_NETIF_SNTP_DEFAULT_CONFIG(cfg.ntp);
    sc.wait_for_sync=false;sc.sync_cb=clock_sync;
    started_ntp=esp_netif_sntp_init(&sc)==ESP_OK;
}
static bool page_read(unsigned seq,Page15 *p){
    return esp_partition_read(stats_part,sector15(seq),p,ST_BLOCK)==ESP_OK&&
           valid_page(p)&&p->seq==seq;
}
static void archive_init(void){
    run_id=esp_random()|1u;
    int32_t site[]={cfg.loc,(int32_t)lround(cfg.lat*1e6),(int32_t)lround(cfg.lon*1e6)};
    site_id=journal_crc(site,sizeof site)^journal_crc(cfg.call,strlen(cfg.call));
    if(cfg.ramOnly)return;
    store_mode=-1;
    stats_part=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,0x40,"rfstats");
    bool legacy=!stats_part;
    if(legacy){
        // Only accept the old project layout. IDF checks chip size and overlap.
        const esp_partition_t *ota=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_OTA,"otadata");
        if(!ota||ota->address!=0x610000||ota->size!=0x2000)return;
        if(esp_partition_register_external(NULL,ST_BASE,ST_SLOTS*ST_BLOCK,"rfstats",
           ESP_PARTITION_TYPE_DATA,0x40,&stats_part)!=ESP_OK)return;
    }
    if(stats_part->address!=ST_BASE||stats_part->size!=ST_SLOTS*ST_BLOCK||
       stats_part->erase_size!=ST_BLOCK||stats_part->readonly)return;
    unsigned high=0;
    for(unsigned i=0;i<ST_SLOTS;i++){
        if(esp_partition_read(stats_part,i*ST_BLOCK,&staging,ST_BLOCK)!=ESP_OK){store_mode=-2;return;}
        if(blank_page(&staging))continue;
        if(!valid_page(&staging)||sector15(staging.seq)!=i*ST_BLOCK){
            if(legacy&&staging.magic!=ST_MAGIC)return;
            bad15++;continue;
        }
        if(staging.seq>high)high=staging.seq;
        if(!(i%16))vTaskDelay(1);
    }
    sequence15=high;store_mode=legacy?2:1;
}
// Caller holds the short RF lock. Flash operations never run in a USB callback.
static void log15(unsigned at,unsigned key,const char *src,char kind,const char *relay,
                  const char *sym,double lat,double lon){
    if(store_mode<=0)return;
    if(pending_count>=ST_N+24){lost15++;return;}
    Sample15 *e=pending+pending_count++;
    *e=(Sample15){.at=at,.key=key,.kind=kind};
    strcpy(e->src,src);
    if(relay)strcpy((char*)e->aux,relay);
    if(sym){
        int32_t coords[2]={(int32_t)lround(lat*1e6),(int32_t)lround(lon*1e6)};
        memcpy(e->aux,coords,8);memcpy(e->aux+8,sym,2);
    }
}
static void page_header(Page15 *p,unsigned seq,unsigned count){
    p->magic=ST_MAGIC;p->seq=seq;p->session=run_id;p->origin=origin15;
    p->count=count;p->uptime=now();p->site=site_id;p->lost=lost15;
}
static void archive_poll(void){
    clock_poll();
    if(store_mode<=0||updating)return;
    static bool need_anchor;
    xSemaphoreTake(lock,portMAX_DELAY);
    unsigned t=now(),n=pending_count;
    bool due=flush_due(n,n?t-pending[0].at:0,t-last_save);
    if(!due&&!(need_anchor&&origin15&&t-last_save>=45)){xSemaphoreGive(lock);return;}
    if(n>ST_N)n=ST_N;
    memset(&staging,0,sizeof staging);
    page_header(&staging,sequence15+1,n);
    memcpy(staging.samples,pending,n*sizeof(Sample15));
    xSemaphoreGive(lock);
    seal_page(&staging);
    size_t off=sector15(staging.seq);
    if(esp_partition_erase_range(stats_part,off,ST_BLOCK)!=ESP_OK||
       esp_partition_write(stats_part,off,&staging,ST_BLOCK)!=ESP_OK||
       !page_read(sequence15+1,&staging)){store_mode=-2;return;}
    xSemaphoreTake(lock,portMAX_DELAY);
    pending_count-=n;memmove(pending,pending+n,pending_count*sizeof(Sample15));
    sequence15=staging.seq;saves15++;last_save=t;need_anchor=!staging.origin;
    xSemaphoreGive(lock);
}
// Incremental, bounded reads. A page is published only after write verification.
static esp_err_t archive_http(httpd_req_t *r){
    char cursor[24]={0},last[24];
    httpd_req_get_hdr_value_str(r,"X-After",cursor,sizeof cursor);
    unsigned after=strtoul(cursor,NULL,10);
    Page15 *p=calloc(1,sizeof *p);
    if(!p)return httpd_resp_send_500(r);
    unsigned head=sequence15;
    if(after>head)after=0;
    if(head-after>ST_SLOTS)after=head-ST_SLOTS;
    unsigned end=head-after>32?after+32:head;
    snprintf(last,sizeof last,"%u",end);
    httpd_resp_set_hdr(r,"X-Sequence",last);
    httpd_resp_set_hdr(r,"X-More",end<head?"1":"0");
    httpd_resp_set_type(r,"application/octet-stream");
    esp_err_t result=ESP_OK;
    for(unsigned i=after+1;i<=end&&i;i++){
        if(!page_read(i,p)||p->site!=site_id)continue;
        if(httpd_resp_send_chunk(r,(char*)p,sizeof *p)!=ESP_OK){result=ESP_FAIL;break;}
    }
    if(result==ESP_OK&&end==head){
        for(unsigned start=0;start<ST_N+24;start+=ST_N){
            memset(p,0,sizeof *p);
            xSemaphoreTake(lock,portMAX_DELAY);
            unsigned n=pending_count>start?pending_count-start:0;
            if(n>ST_N)n=ST_N;
            bool stable=sequence15==head;
            page_header(p,0,n);
            memcpy(p->samples,pending+start,n*sizeof(Sample15));
            xSemaphoreGive(lock);
            if(!stable){result=ESP_FAIL;break;}
            if(httpd_resp_send_chunk(r,(char*)p,64+n*sizeof(Sample15))!=ESP_OK){result=ESP_FAIL;break;}
            if(n<ST_N)break;
        }
    }
    free(p);
    return result==ESP_OK?httpd_resp_send_chunk(r,NULL,0):result;
}
static void archive_status(cJSON *j){
    cJSON_AddStringToObject(j,"ntp",cfg.ntp);
    cJSON_AddBoolToObject(j,"ramOnly",cfg.ramOnly);
    cJSON_AddNumberToObject(j,"origin",origin15);
    cJSON_AddNumberToObject(j,"synced",ntp_at);
    cJSON_AddNumberToObject(j,"storage",store_mode);
    cJSON_AddNumberToObject(j,"writes",saves15);
    cJSON_AddNumberToObject(j,"badPages",bad15);
    cJSON_AddNumberToObject(j,"lost",lost15);
    cJSON_AddNumberToObject(j,"run",run_id);
}
