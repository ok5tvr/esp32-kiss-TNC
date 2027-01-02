#include "objects.h"
static Object22 objects22[4];
static unsigned due22[4][2],last22[4][2];
static SemaphoreHandle_t mutex22;
static const char *keys22[]={"obj22a","obj22b","obj22c","obj22d"};
static void init22(void){
    mutex22=xSemaphoreCreateMutex();
    if(!mutex22)return;
    for(int i=0;i<4;i++){
        Object22 o;
        size_t n=sizeof o;
        if(nvs_get_blob(nv,keys22[i],&o,&n)==ESP_OK&&n==sizeof o&&valid22(&o)){
            objects22[i]=o;
            due22[i][0]=due22[i][1]=now()+60+i*30;
        }
    }
}
static unsigned send22(int i,unsigned mask,bool kill){
    if(paused||updating||!address(cfg.call)||!strncmp(cfg.call,"NOCALL",6))return 0;
    Object22 *o=&objects22[i];
    char s[100];packet22(s,o,kill);
    unsigned done=0;
    if((mask&1)&&send_info(s,"Object"))done|=1;
    if((mask&2)&&igate19()&&tele_send(false,s))done|=2;
    for(int k=0;k<2;k++)if(mask&(1u<<k)){
        if(done&(1u<<k))last22[i][k]=now()+1;
        due22[i][k]=now()+((done&(1u<<k))?o->minutes*60:60);
    }
    return done;
}
static void tick22(void){
    if(!mutex22||xSemaphoreTake(mutex22,0)!=pdTRUE)return;
    for(int i=0;i<4;i++)if(objects22[i].automatic){
        unsigned mask=0;
        for(int k=0;k<2;k++)if(now()>=due22[i][k])mask|=objects22[i].channels&(1u<<k);
        if(mask)send22(i,mask,false);
    }
    xSemaphoreGive(mutex22);
}
static bool read22(cJSON *j,Object22 *o){
    double m=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"minutes"));
    if(!(m>=10&&m<=1440&&m==floor(m)))return false;
    o->minutes=m;
    o->lat=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"lat"));
    o->lon=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"lon"));
    o->automatic=cJSON_IsTrue(cJSON_GetObjectItem(j,"auto"));
    o->channels=(cJSON_IsTrue(cJSON_GetObjectItem(j,"rf"))?1:0)|(cJSON_IsTrue(cJSON_GetObjectItem(j,"is"))?2:0);
    return field(j,"name",o->name,sizeof o->name,false)&&field(j,"note",o->note,sizeof o->note,false)&&
        field(j,"sym",o->sym,sizeof o->sym,false)&&valid22(o);
}
static esp_err_t web22(httpd_req_t *r,cJSON *j){
    const char *a=cJSON_GetStringValue(cJSON_GetObjectItem(j,"action"));
    double index=cJSON_GetNumberValue(cJSON_GetObjectItem(j,"slot"));
    if(!a||!(index>=0&&index<4&&index==floor(index))||!mutex22||updating||
       xSemaphoreTake(mutex22,pdMS_TO_TICKS(500))!=pdTRUE)
        return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Object");
    int i=(int)index;
    Object22 o=objects22[i];
    bool save=!strcmp(a,"save"),kill=!strcmp(a,"kill"),send=!strcmp(a,"send");
    bool ok=!strcmp(a,"list")||((send||kill)&&o.name[0]);
    unsigned done=0;
    if(save){
        memset(&o,0,sizeof o);
        ok=read22(j,&o);
        for(int k=0;k<4&&ok;k++)if(k!=i&&!strcasecmp(o.name,objects22[k].name))ok=false;
    }
    if(kill)o.automatic=0;
    if(ok&&(save||kill)&&memcmp(&objects22[i],&o,sizeof o)){
        ok=nvs_set_blob(nv,keys22[i],&o,sizeof o)==ESP_OK&&nvs_commit(nv)==ESP_OK;
        if(ok){
            if(strcmp(o.name,objects22[i].name))memset(last22[i],0,sizeof last22[i]);
            objects22[i]=o;
            due22[i][0]=due22[i][1]=now()+60+i*30;
        }
    }
    if(ok&&(send||kill))done=send22(i,o.channels,kill);
    cJSON *root=cJSON_CreateObject();
    if(ok&&root){
        cJSON_AddNumberToObject(root,"done",done);
        cJSON *arr=cJSON_AddArrayToObject(root,"items");
        for(int k=0;k<4;k++){
            Object22 *p=&objects22[k];cJSON *v=cJSON_CreateObject();
            if(!arr||!v){cJSON_Delete(v);ok=false;break;}
            cJSON_AddItemToArray(arr,v);
            cJSON_AddStringToObject(v,"name",p->name);
            cJSON_AddStringToObject(v,"sym",p->sym);
            cJSON_AddStringToObject(v,"note",p->note);
            cJSON_AddNumberToObject(v,"lat",p->lat);
            cJSON_AddNumberToObject(v,"lon",p->lon);
            cJSON_AddNumberToObject(v,"minutes",p->minutes);
            cJSON_AddNumberToObject(v,"channels",p->channels);
            cJSON_AddBoolToObject(v,"auto",p->automatic);
            for(int b=0;b<2;b++)if(last22[k][b])
                cJSON_AddNumberToObject(v,b?"is":"rf",now()+1-last22[k][b]);
        }
    }
    xSemaphoreGive(mutex22);
    char *body=ok&&root?cJSON_PrintUnformatted(root):NULL;cJSON_Delete(root);
    if(!body)return httpd_resp_send_err(r,HTTPD_400_BAD_REQUEST,"Object");
    httpd_resp_set_type(r,"application/json");
    esp_err_t result=httpd_resp_sendstr(r,body);free(body);return result;
}
