// USB bridge profiles, interface 0, hardware flow control disabled.
// CH34x, CP210x and classic PL2303HX use different vendor requests.
typedef struct {uint16_t vid,pid;const char *name;} Adapter;
static const Adapter adapters[]={
    {0x36b7,0xffff,"Fusion CDC"},{0x1a86,0x7523,"CH340"},
    {0x10c4,0xea60,"CP210x"},{0x067b,0x2303,"PL2303HX"},
    {0x1a86,0x5523,"CH341"}
};
static esp_err_t serial_setup(cdc_acm_dev_hdl_t dev,unsigned idx,unsigned baud){
    uint8_t line[7]={baud,baud>>8,baud>>16,baud>>24,0,0,8},reply[2];
#define REQUEST(type,cmd,v,i,n,data) do { \
    esp_err_t status16=cdc_acm_host_send_custom_request(dev,type,cmd,v,i,n,data); \
    if(status16!=ESP_OK)return status16; \
} while(0)
    switch(adapters[idx].vid){
    case 0x10c4:
        REQUEST(0x41,0,1,0,0,NULL);
        REQUEST(0x41,0x1e,0,0,4,line);
        REQUEST(0x41,3,0x0800,0,0,NULL);
        REQUEST(0x41,7,0x0300,0,0,NULL);
        break;
    case 0x1a86:{
        REQUEST(0xc0,0x5f,0,0,2,reply);
        unsigned version=reply[0];
        REQUEST(0x40,0xa1,0,0,0,NULL);
        unsigned rate=baud<=19200?750000:6000000;
        unsigned divisor=(rate+baud/2)/baud;
        unsigned value=((256-divisor)<<8)|(baud<=19200?2:3);
        if(version>0x27)value|=0x80;
        REQUEST(0x40,0x9a,0x1312,value,0,NULL);
        if(version>=0x30)REQUEST(0x40,0x9a,0x2518,0xc3,0,NULL);
        REQUEST(0x40,0xa4,0xff,0,0,NULL);
        break;
    }
    case 0x067b:
        for(unsigned pass=0;pass<2;pass++){
            REQUEST(0xc0,1,0x8484,0,1,reply);
            REQUEST(0x40,1,0x0404,pass,0,NULL);
            REQUEST(0xc0,1,0x8484,0,1,reply);
            REQUEST(0xc0,1,0x8383,0,1,reply);
        }
        REQUEST(0x40,1,0,1,0,NULL);
        REQUEST(0x40,1,1,0,0,NULL);
        REQUEST(0x40,1,2,0x44,0,NULL);
        REQUEST(0x40,1,8,0,0,NULL);
        REQUEST(0x40,1,9,0,0,NULL);
        REQUEST(0x21,0x20,0,0,7,line);
        REQUEST(0x21,0x22,0,0,0,NULL);
        break;
    default:return ESP_ERR_NOT_SUPPORTED;
    }
#undef REQUEST
    return ESP_OK;
}
