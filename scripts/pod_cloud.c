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
#include "esp_random.h"
#include "esp_timer.h"
#include "nvs.h"
#include "cJSON.h"
#include "muse_chat.h"
#include "muse_state.h"
extern void pod_reply_show(const char *text);
#include "esp_heap_caps.h"
#include "pod_models.h"

#define API "https://pod.pubblica.app/api/"
#define POD_NAMESPACE "pod_cloud"
#define LIMIT 32768
static atomic_bool busy;
static atomic_uint epoch;
static portMUX_TYPE guard = portMUX_INITIALIZER_UNLOCKED;
static char code[7], model[52];
static char engine[224]="muse", voice_engine[224];
static bool audio_supported, local_active;
static int64_t deadline;
static unsigned displayed;

typedef enum { PAIR, CHECK, TEXT, VOICE, LIST_MODELS, CHOOSE_MODEL, SYNC_MODEL } action_t;
static pod_models_t *catalog;
static pod_result_t catalog_state;
typedef struct { action_t action; char *value; unsigned epoch; size_t bytes; char voice[224]; } work_t;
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
    if (nvs_open(POD_NAMESPACE,NVS_READONLY,&h)!=ESP_OK) return false;
    bool ok = nvs_get_str(h,"token",token,&n)==ESP_OK && n==44;
    nvs_close(h);
    return ok;
}

static bool save_token(const char *token)
{
    nvs_handle_t h;
    if (nvs_open(POD_NAMESPACE,NVS_READWRITE,&h)!=ESP_OK) return false;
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
    voice_engine[0]=0;
    audio_supported=false;
    pod_models_t *old=catalog;
    catalog=NULL;
    catalog_state=MODELS_PAIR;
    deadline=0;
    portEXIT_CRITICAL(&guard);
    free(old);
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

static cJSON *transfer(const char *url,const char *token,const char *mac,const char *claim,const char *id,const char *text,const work_t *audio)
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
        .url=url, .method=HTTP_METHOD_POST, .timeout_ms=(text||audio)?52000:10000,
        .crt_bundle_attach=esp_crt_bundle_attach,
        .disable_auto_redirect=true,
        .event_handler=collect,.user_data=&r,.buffer_size=2048
    };
    esp_http_client_handle_t c=payload&&r.bytes?esp_http_client_init(&config):NULL;
    if(c){
        char auth[60];
        if(token){
            snprintf(auth,sizeof auth,"Bearer %s",token);
            esp_http_client_set_header(c,"Authorization",auth);
        }
        esp_http_client_set_header(c,"Content-Type",audio?"application/octet-stream":"application/json");
        esp_http_client_set_header(c,"X-Pod","1");
        if(text||audio){
            char request[33];
            for(int i=0;i<4;i++)snprintf(request+8*i,9,"%08lx",(unsigned long)esp_random());
            esp_http_client_set_header(c,"X-Pod-Request",request);
        }
        if(audio){
            esp_http_client_set_header(c,"X-Pod-Mac",mac);
            esp_http_client_set_header(c,"X-Pod-Model",audio->voice);
            esp_http_client_set_post_field(c,audio->value,audio->bytes);
        }else esp_http_client_set_post_field(c,payload,strlen(payload));
        if(esp_http_client_perform(c)==ESP_OK && esp_http_client_get_status_code(c)==200 && r.len<=LIMIT)
            result=cJSON_ParseWithLengthOpts(r.bytes,r.len+1,NULL,true);
        esp_http_client_cleanup(c);
    }
    free(r.bytes);
    cJSON_free(payload);
    return result;
}

#define post(url,token,mac,claim,id,text) transfer(url,token,mac,claim,id,text,NULL)

void pod_local_active(bool active)
{
    portENTER_CRITICAL(&guard);
    local_active=active;
    portEXIT_CRITICAL(&guard);
}

bool pod_voice_toggle(void)
{
    portENTER_CRITICAL(&guard);
    bool ok=voice_engine[0] || audio_supported;
    if(voice_engine[0])voice_engine[0]=0;
    else if(ok)strcpy(voice_engine,engine);
    portEXIT_CRITICAL(&guard);
    return ok;
}

const char *pod_voice_name(void)
{
    static char name[224];
    portENTER_CRITICAL(&guard);
    strcpy(name,voice_engine[0]?voice_engine:"Muse");
    portEXIT_CRITICAL(&guard);
    return name;
}

int pod_voice_route(char *dest,unsigned *owner)
{
    portENTER_CRITICAL(&guard);
    *owner=atomic_load(&epoch);
    strcpy(dest,voice_engine);
    int route=local_active ? -1 : !dest[0] ? 0 :
              (audio_supported && !strcmp(dest,engine) && !atomic_load(&busy)) ? 1 : -1;
    portEXIT_CRITICAL(&guard);
    return route;
}

static const char *field(cJSON *obj,const char *name)
{
    return cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(obj,name));
}

static void publish_models(unsigned owner,pod_result_t state,pod_models_t *list)
{
    portENTER_CRITICAL(&guard);
    if(owner==atomic_load(&epoch)){
        pod_models_t *old=catalog;
        catalog=list;
        list=old;
        catalog_state=state;
    }
    portEXIT_CRITICAL(&guard);
    free(list);
}

pod_result_t pod_models_poll(pod_models_t **out)
{
    portENTER_CRITICAL(&guard);
    pod_result_t state=catalog_state;
    *out=catalog;
    catalog=NULL;
    catalog_state=MODELS_WAIT;
    portEXIT_CRITICAL(&guard);
    return state;
}

static pod_models_t *read_models(cJSON *info)
{
    cJSON *rows=cJSON_GetObjectItemCaseSensitive(info,"models");
    const char *source=field(info,"source");
    if(!field(info,"model") || !cJSON_IsArray(rows))return NULL;
    size_t n=cJSON_GetArraySize(rows)+1;
    pod_models_t *list=heap_caps_calloc(1,sizeof *list+n*sizeof(pod_model_t),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(!list)return NULL;
    list->key=source && strcmp(source,"none");
    list->items[list->count++]=(pod_model_t){.id="muse",.name="Muse",.category="Predefinito"};
    cJSON *row;
    cJSON_ArrayForEach(row,rows){
        const char *id=field(row,"id"), *name=field(row,"name"), *category=field(row,"category");
        pod_model_t *item=&list->items[list->count];
        if(!id || !*id || strlen(id)>=sizeof item->id || !name || !*name)continue;
        strcpy(item->id,id);
        strlcpy(item->name,name,sizeof item->name);
        strlcpy(item->category,category?category:"OpenRouter",sizeof item->category);
        item->audio=cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(row,"audio"));
        ++list->count;
    }
    return list;
}

static void worker(void *arg)
{
    work_t *w=arg;
    char mac[13], token[44]={0};
    mac_string(mac);
    cJSON *info=NULL;
    if(w->action==VOICE){
        pod_reply_show("");
        if(load_token(token) && w->epoch==atomic_load(&epoch))
            info=transfer(API "voice",token,mac,NULL,NULL,NULL,w);
        const char *reply=field(info,"reply");
        if(w->epoch==atomic_load(&epoch)){
            pod_reply_show(reply && *reply ? reply : "Voce non confermata. Verifica in console.");
        }else pod_reply_show(NULL);
    }else if(w->action==PAIR){
        info=post(API "claim",NULL,mac,w->value,NULL,NULL);
        const char *value=field(info,"token");
        bool ok=value && strlen(value)==43 && w->epoch==atomic_load(&epoch) && save_token(value);
        if(ok && w->epoch!=atomic_load(&epoch)){save_token(NULL);ok=false;}
        printf("@pod {\"ok\":%s}\n",ok?"true":"false");
        fflush(stdout);
    }else if(w->action==CHOOSE_MODEL){
        pod_model_t *item=(pod_model_t *)w->value;
        if(load_token(token) && w->epoch==atomic_load(&epoch))
            info=post(API "choose",token,mac,NULL,item->id,NULL);
        const char *id=field(info,"model");
        bool ok=id && !strcmp(id,item->id);
        portENTER_CRITICAL(&guard);
        if(ok && w->epoch==atomic_load(&epoch)){
            strcpy(engine,id);
            audio_supported=item->audio;
        }
        portEXIT_CRITICAL(&guard);
        publish_models(w->epoch,ok?MODELS_SAVED:MODELS_ERROR,NULL);
    }else{
        bool paired=load_token(token);
        if(paired)info=post(API "device",token,mac,NULL,NULL,NULL);
        const char *id=field(info,"model");
        if(id||!paired){
            portENTER_CRITICAL(&guard);
            bool audio=id && strlen(id)<sizeof engine && cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(info,"audio"));
            if(w->epoch==atomic_load(&epoch)){
                strlcpy(engine,id?id:"muse",sizeof engine);
                audio_supported=audio;
            }
            portEXIT_CRITICAL(&guard);
        }
        if(w->action==LIST_MODELS){
            pod_models_t *list=paired?read_models(info):NULL;
            publish_models(w->epoch,list?MODELS_READY:paired?MODELS_ERROR:MODELS_PAIR,list);
        }else if(w->action==SYNC_MODEL){
            /* Refresh the badge once after Wi-Fi connects, without exposing an OTP. */
        }else if(w->action==CHECK){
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
            pod_reply_show("");
            cJSON *answer=id&&w->epoch==atomic_load(&epoch)?post(API "chat",token,mac,NULL,id,w->value):NULL;
            const char *reply=field(answer,"reply");
            if(reply&&w->epoch==atomic_load(&epoch)){
                muse_hatch_console("final",reply,"\"msg\":0");
                muse_hatch_console("done",NULL,"\"messages\":1,\"complete\":true");
                pod_reply_show(*reply ? reply : "Risposta vuota");
            }else {
                pod_reply_show(NULL);
                muse_hatch_console("error","POD console unavailable",NULL);
            }
            cJSON_Delete(answer);
        }
    }
    cJSON_Delete(info);
    free(w->value);free(w);
    atomic_store(&busy,false);
    vTaskDeleteWithCaps(NULL);
}

static bool start_work(action_t action,char *value,size_t bytes,const char *voice,unsigned owner)
{
    if(atomic_exchange(&busy,true)){free(value);return false;}
    work_t *w=malloc(sizeof *w);
    if(w){
        *w=(work_t){.action=action,.value=value,.epoch=owner,.bytes=bytes};
        if(voice)strlcpy(w->voice,voice,sizeof w->voice);
        if(xTaskCreateWithCaps(worker,"pod_cloud",12288,w,2,NULL,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)==pdPASS)return true;
    }
    free(w);free(value);atomic_store(&busy,false);
    return false;
}

static bool start(action_t action,char *value)
{
    return start_work(action,value,0,NULL,atomic_load(&epoch));
}

bool pod_submit_audio(int16_t *samples,size_t frames,const char *voice,unsigned owner)
{
    return start_work(VOICE,(char *)samples,frames*sizeof(*samples),voice,owner);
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

bool pod_models_sync(void){return start(SYNC_MODEL,NULL);}

bool pod_models_request(const pod_model_t *choice)
{
    if(atomic_load(&busy))return false;
    pod_models_t *old;
    pod_models_poll(&old);
    free(old);
    if(!choice)return start(LIST_MODELS,NULL);
    pod_model_t *copy=malloc(sizeof *copy);
    if(!copy)return false;
    *copy=*choice;
    return start(CHOOSE_MODEL,(char *)copy);
}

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
