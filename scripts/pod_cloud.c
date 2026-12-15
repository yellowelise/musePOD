/* TriviaPOD: use only the station MAC and a per-device token. The OpenRouter
 * credential never enters the firmware. Pair only from the wired console. */
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_mac.h"
#include "esp_timer.h"
#include "nvs.h"
#include "cJSON.h"
#include "muse_chat.h"
#include "muse_state.h"

#define API "https://pod.pubblica.app/api/"
#define LIMIT 32768
static atomic_bool busy;
static atomic_uint epoch;
static portMUX_TYPE guard = portMUX_INITIALIZER_UNLOCKED;
static char code[7], model[52];
static char engine[52]="muse";
static int64_t deadline;
static unsigned displayed;

typedef enum { PAIR, CHECK, TEXT } action_t;
typedef struct { action_t action; char *value; unsigned epoch; } work_t;
typedef struct { char *bytes; size_t len; } response_t;

static void mac_string(char out[13])
{
    uint8_t m[6] = {0};
    esp_read_mac(m, ESP_MAC_WIFI_STA);
    snprintf(out,13,"%02X%02X%02X%02X%02X%02X",m[0],m[1],m[2],m[3],m[4],m[5]);
}

static bool load_token(char token[44])
{
    nvs_handle_t h;
    size_t n = 44;
    if (nvs_open("pod_cloud",NVS_READONLY,&h)!=ESP_OK) return false;
    bool ok = nvs_get_str(h,"token",token,&n)==ESP_OK && n==44;
    nvs_close(h);
    return ok;
}

static bool save_token(const char *token)
{
    nvs_handle_t h;
    if (nvs_open("pod_cloud",NVS_READWRITE,&h)!=ESP_OK) return false;
    esp_err_t rc = token ? nvs_set_str(h,"token",token) : nvs_erase_key(h,"token");
    bool ok = rc==ESP_OK && nvs_commit(h)==ESP_OK;
    nvs_close(h);
    return ok;
}

void pod_cloud_forget(void)
{
    atomic_fetch_add(&epoch,1);
    save_token(NULL);
    portENTER_CRITICAL(&guard);
    memset(code,0,sizeof code);
    model[0]=0;
    strcpy(engine,"muse");
    deadline=0;
    portEXIT_CRITICAL(&guard);
}

static esp_err_t collect(esp_http_client_event_t *event)
{
    if(event->event_id==HTTP_EVENT_ON_DATA && event->data_len>0){
        response_t *r=event->user_data;
        if(r->len+(size_t)event->data_len>LIMIT){r->len=LIMIT+1;return ESP_FAIL;}
        memcpy(r->bytes+r->len,event->data,event->data_len);
        r->len+=event->data_len;
    }
    return ESP_OK;
}

static cJSON *post(const char *url,const char *token,const char *mac,const char *claim,const char *id,const char *text)
{
    cJSON *body=cJSON_CreateObject(),*result=NULL;
    if(!body || !cJSON_AddStringToObject(body,"mac",mac) ||
        (claim&&!cJSON_AddStringToObject(body,"code",claim)) ||
        (id&&!cJSON_AddStringToObject(body,"model",id)) ||
        (text&&!cJSON_AddStringToObject(body,"text",text))){cJSON_Delete(body);return NULL;}
    char *payload=cJSON_PrintUnformatted(body);
    cJSON_Delete(body);
    response_t r={.bytes=calloc(1,LIMIT+1)};
    esp_http_client_config_t config={
        .url=url, .method=HTTP_METHOD_POST, .timeout_ms=text?52000:10000,
        .crt_bundle_attach=esp_crt_bundle_attach,.disable_auto_redirect=true,
        .event_handler=collect,.user_data=&r,.buffer_size=2048
    };
    esp_http_client_handle_t c=payload&&r.bytes?esp_http_client_init(&config):NULL;
    if(c){
        char auth[60];
        if(token){
            snprintf(auth,sizeof auth,"Bearer %s",token);
            esp_http_client_set_header(c,"Authorization",auth);
        }
        esp_http_client_set_header(c,"Content-Type","application/json");
        esp_http_client_set_header(c,"X-Pod","1");
        esp_http_client_set_post_field(c,payload,strlen(payload));
        if(esp_http_client_perform(c)==ESP_OK && esp_http_client_get_status_code(c)==200 && r.len<=LIMIT)
            result=cJSON_ParseWithLengthOpts(r.bytes,r.len+1,NULL,true);
        esp_http_client_cleanup(c);
    }
    free(r.bytes);
    cJSON_free(payload);
    return result;
}

static const char *field(cJSON *obj,const char *name)
{
    return cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(obj,name));
}

static void worker(void *arg)
{
    work_t *w=arg;
    char mac[13], token[44]={0};
    mac_string(mac);
    cJSON *info=NULL;
    if(w->action==PAIR){
        info=post(API "claim",NULL,mac,w->value,NULL,NULL);
        const char *value=field(info,"token");
        bool ok=value && strlen(value)==43 && w->epoch==atomic_load(&epoch) && save_token(value);
        if(ok && w->epoch!=atomic_load(&epoch)){save_token(NULL);ok=false;}
        printf("@pod {\"ok\":%s}\n",ok?"true":"false");
        fflush(stdout);
    }else{
        bool paired=load_token(token);
        if(paired)info=post(API "device",token,mac,NULL,NULL,NULL);
        const char *id=field(info,"model");
        if(id||!paired){
            portENTER_CRITICAL(&guard);
            if(w->epoch==atomic_load(&epoch))strlcpy(engine,id?id:"muse",sizeof engine);
            portEXIT_CRITICAL(&guard);
        }
        if(w->action==CHECK){
            cJSON *otp=cJSON_GetObjectItemCaseSensitive(info,"otp");
            const char *digits=field(otp,"code");
            int seconds=otp?cJSON_GetNumberValue(cJSON_GetObjectItemCaseSensitive(otp,"seconds")):0;
            bool valid=digits && strlen(digits)==6 && strspn(digits,"0123456789")==6 && seconds>0 && seconds<=90;
            char label[52];
            snprintf(label,sizeof label,"%s",id?id:paired?"Console non raggiungibile":"Da associare via USB");
            int64_t until=esp_timer_get_time()+(int64_t)seconds*1000000;
            portENTER_CRITICAL(&guard);
            if(w->epoch==atomic_load(&epoch)){
                if(valid)memcpy(code,digits,7);else code[0]=0;
                strcpy(model,label);deadline=until;++displayed;
            }
            portEXIT_CRITICAL(&guard);
        }else if(w->epoch==atomic_load(&epoch) && (!paired || (id&&!strcmp(id,"muse")))){
            muse_hatch_text_turn(w->value);
            w->value=NULL;
        }else{
            cJSON *answer=id&&w->epoch==atomic_load(&epoch)?post(API "chat",token,mac,NULL,id,w->value):NULL;
            const char *reply=field(answer,"reply");
            if(reply&&w->epoch==atomic_load(&epoch)){
                muse_hatch_console("final",reply,"\"msg\":0");
                muse_hatch_console("done",NULL,"\"messages\":1,\"complete\":true");
                muse_state_set_caption("%s",reply);
                muse_state_poke();
            }else muse_hatch_console("error","POD console unavailable",NULL);
            cJSON_Delete(answer);
        }
    }
    cJSON_Delete(info);
    free(w->value);free(w);
    atomic_store(&busy,false);
    vTaskDeleteWithCaps(NULL);
}

static bool start(action_t action,char *value)
{
    if(atomic_exchange(&busy,true)){free(value);return false;}
    work_t *w=malloc(sizeof *w);
    if(w){
        *w=(work_t){action,value,atomic_load(&epoch)};
        if(xTaskCreateWithCaps(worker,"pod_cloud",12288,w,2,NULL,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)==pdPASS)return true;
    }
    free(w);free(value);atomic_store(&busy,false);
    return false;
}

bool pod_cloud_wired(const char *line)
{
    if(!strcmp(line,"pod.mac")){
        char mac[13];mac_string(mac);
        printf("@pod {\"mac\":\"%s\"}\n",mac);
    }else if(!strncmp(line,"pod.pair=",9)){
        const char *s=line+9;
        if(strlen(s)==24 && strspn(s,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_")==24){
            char *copy=strdup(s);
            if(copy&&start(PAIR,copy))return true;
        }
        printf("@pod {\"ok\":false}\n");
    }else return false;
    fflush(stdout);
    return true;
}

void pod_cloud_text(char *text)
{
    if(!start(TEXT,text))muse_hatch_console("error","POD busy",NULL);
}

bool pod_cloud_check(void){return start(CHECK,NULL);}

/* Read by the LVGL thread after a console refresh or a wired turn. */
const char *pod_brand_id(void)
{
    static char snapshot[sizeof engine];
    portENTER_CRITICAL(&guard);
    strcpy(snapshot,engine);
    portEXIT_CRITICAL(&guard);
    return snapshot;
}

unsigned pod_cloud_screen(char *out,size_t cap)
{
    char mac[13],digits[7],name[52];
    mac_string(mac);
    int64_t t=esp_timer_get_time();
    portENTER_CRITICAL(&guard);
    if(t>=deadline)memset(code,0,sizeof code);
    unsigned version=displayed;
    strcpy(digits,code);strcpy(name,model);
    portEXIT_CRITICAL(&guard);
    snprintf(out,cap,"MAC %s\n\n%s\n\n%s",mac,name,digits[0]?digits:"Nessun codice attivo");
    return version;
}
