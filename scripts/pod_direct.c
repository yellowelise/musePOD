/* TriviaPOD standalone: the wired console provisions a dedicated key.
 * Inference and key validation go only to OpenRouter, with verified HTTPS. */
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp32s3/rom/tjpgd.h"
#include "mbedtls/base64.h"
#include "nvs.h"
#include "cJSON.h"
#include "muse_chat.h"
#include "muse_state.h"
#include "muse_settings.h"
#include "muse_voice.h"
extern void pod_reply_show(const char *text);
#include "muse_ui.h"
#include "muse_wifi.h"
#include "pod_models.h"
#include "pod_tone_api.h"
#include "pod_lua.h"

#define ROUTER "https://openrouter.ai/api/v1/"
#define STORAGE "pod_direct"
#define KEY_SIZE 232
#define RAM (MALLOC_CAP_8BIT|MALLOC_CAP_SPIRAM)
typedef struct {
    const char *id,*name,*category,*prompt;
    bool audio,image;
} model_t;
static const model_t models[]={
#include "pod_catalog.h"
};
#define COUNT ((int)(sizeof(models)/sizeof(models[0])))
static atomic_bool busy,configured,blocked,loaded,muted;
static atomic_int selected;
static atomic_uint generation,revision;
static pod_models_t *menu;
static pod_result_t result;
static _Atomic(const char *) notice="Pronto";
typedef enum { PROVISION, TEST, REMOVE, CHECK, TEXT, VOICE, REOPEN, EXPORT_JPEG, READ_SAVED } action_t;
typedef struct { action_t action; char *input; size_t len; unsigned owner; int index; } job_t;
/* Only one router worker runs at a time. Use the HTTPS reply's timestamp
 * when the POD hasn't received a clock from a paired phone yet. */
static int64_t router_time;
#include "pod_saved_turns.h"
static atomic_int live_tone;

int pod_tone_get(void){return live_tone;}
bool pod_tone_save(int profile)
{
    if(profile<0 || profile>=POD_TONES || muse_voice_in_call())return false;
    if(profile==live_tone)return true;
    nvs_handle_t h;
    if(nvs_open("pod_sound",NVS_READWRITE,&h)!=ESP_OK)return false;
    bool ok=nvs_set_u8(h,"live_tone",profile)==ESP_OK && nvs_commit(h)==ESP_OK;
    nvs_close(h);
    if(ok)live_tone=profile;
    return ok;
}

static void wipe(void *ptr,size_t n)
{
    volatile unsigned char *p=ptr;
    while(n--)*p++=0;
}

static int find_model(const char *id)
{
    for(int i=0;i<COUNT;i++)if(!strcmp(models[i].id,id))return i;
    return -1;
}

static bool read_key(char key[KEY_SIZE])
{
    nvs_handle_t h;
    size_t n=KEY_SIZE;
    if(nvs_open(STORAGE,NVS_READONLY,&h)!=ESP_OK)return false;
    bool ok=nvs_get_str(h,"key",key,&n)==ESP_OK && n>26 && !strncmp(key,"sk-or-",6);
    nvs_close(h);
    return ok;
}

static bool set_value(const char *field,const char *value)
{
    nvs_handle_t h;
    if(nvs_open(STORAGE,NVS_READWRITE,&h)!=ESP_OK)return false;
    esp_err_t err=value?nvs_set_str(h,field,value):nvs_erase_all(h);
    bool ok=err==ESP_OK && nvs_commit(h)==ESP_OK;
    nvs_close(h);
    return ok;
}

void pod_cloud_forget(void)
{
    pod_lua_forget();
    ++generation;
    archive_forget();
    pod_reply_show(NULL);
    selected=0;
    configured=false;
    muted=false;
    set_value(NULL,NULL);
}

bool pod_models_sync(void)
{
    if(loaded)return true;
    if(atomic_exchange(&busy,true))return false;
    char key[KEY_SIZE]={0},id[224]={0},voice[8]={0};
    configured=read_key(key);
    wipe(key,sizeof key);
    nvs_handle_t h;
    if(nvs_open("pod_sound",NVS_READONLY,&h)==ESP_OK){
        uint8_t tone;
        if(nvs_get_u8(h,"live_tone",&tone)==ESP_OK && tone<POD_TONES)live_tone=tone;
        nvs_close(h);
    }
    if(configured && nvs_open(STORAGE,NVS_READONLY,&h)==ESP_OK){
        size_t n=sizeof id;
        if(nvs_get_str(h,"model",id,&n)==ESP_OK){
            int index=find_model(id);
            if(index>0)selected=index;
        }
        n=sizeof voice;
        muted=nvs_get_str(h,"voice",voice,&n)==ESP_OK && !strcmp(voice,"off");
        nvs_close(h);
    }
    loaded=true;
    busy=false;
    return true;
}

/* Live is a Muse microphone mode. Never expose it as an OpenRouter ID. */
bool pod_live_enabled(void)
{
    return loaded && !blocked && !selected && !muse_settings_voice_notes();
}
const char *pod_brand_id(void)
{
    int i=selected;
    return !i && !muse_settings_voice_notes()?"muse/live":models[i].id;
}
void pod_local_active(bool active){blocked=active;}
const char *pod_voice_name(void)
{
    int i=selected;
    return !i?(muse_settings_voice_notes()?"Muse":"Muse Live"):muted?"Disattivata":models[i].name;
}
bool pod_voice_toggle(void)
{
    if(!selected || atomic_exchange(&busy,true))return false;
    bool off=!muted;
    bool ok=set_value("voice",off?"off":"on");
    if(ok){muted=off;++generation;}
    busy=false;
    return ok;
}

int pod_voice_route(char *dest,unsigned *owner)
{
    dest[0]=0;
    if(!pod_models_sync() || blocked || busy)return -1;
    *owner=generation;
    int i=selected;
    if(!i)return 0;
    if(!configured || muted)return -1;
    strcpy(dest,models[i].id);
    return 1;
}

/* The model menu stays usable even before Wi-Fi connects. */
bool pod_models_request(const pod_model_t *choice)
{
    if(!pod_models_sync())return false;
    free(menu);
    menu=NULL;
    result=MODELS_ERROR;
    if(choice){
        bool live=!strcmp(choice->id,"muse/live");
        int i=live?0:find_model(choice->id);
        if(i<0 || (i && !configured) || muse_voice_in_call() || atomic_exchange(&busy,true))return false;
        if(set_value("model",models[i].id)){
            if(muse_settings_voice_notes()==live)muse_settings_set_voice_notes(!live);
            selected=i;
            ++generation;
            result=MODELS_SAVED;
        }
        busy=false;
    }else{
        menu=heap_caps_calloc(1,sizeof *menu+(COUNT+1)*sizeof(pod_model_t),RAM);
        if(!menu)return false;
        menu->key=configured;
        menu->count=COUNT+1;
        menu->items[1]=(pod_model_t){.id="muse/live",.name="Muse Live",.category="Conferme a voce in chiamata",.audio=true};
        for(int i=0;i<COUNT;i++){
            pod_model_t *m=&menu->items[i?i+1:0];
            strlcpy(m->id,models[i].id,sizeof m->id);
            strlcpy(m->name,models[i].name,sizeof m->name);
            strlcpy(m->category,i?models[i].category:"Note e conferme via app",sizeof m->category);
            m->audio=models[i].audio;
        }
        result=MODELS_READY;
    }
    return true;
}
pod_result_t pod_models_poll(pod_models_t **out)
{
    *out=menu;
    menu=NULL;
    pod_result_t state=result;
    result=MODELS_WAIT;
    return state;
}

typedef struct {char *data;size_t len,cap;} buffer_t;
static esp_err_t collect(esp_http_client_event_t *event)
{
    if(event->event_id==HTTP_EVENT_ON_HEADER && event->header_key && event->header_value &&
       !strcasecmp(event->header_key,"Date")){
        struct tm date={0};
        const char *end=strptime(event->header_value,"%a, %d %b %Y %H:%M:%S GMT",&date);
        /* SDK keeps libc on UTC and applies the user's offset at display time. */
        if(end && !*end && date.tm_year>=120 && date.tm_year<200)
            router_time=(int64_t)mktime(&date)*1000;
    }
    if(event->event_id!=HTTP_EVENT_ON_DATA || event->data_len<=0)return ESP_OK;
    buffer_t *buf=event->user_data;
    if(buf->len+(size_t)event->data_len>buf->cap){buf->len=buf->cap+1;return ESP_FAIL;}
    memcpy(buf->data+buf->len,event->data,event->data_len);
    buf->len+=event->data_len;
    return ESP_OK;
}

/* No redirects or automatic retry of requests that could incur charges. */
static char *request(const char *url,const char *key,const char *body,bool image,int *status)
{
    router_time=0;
    *status=0;
    size_t capacity=image?768*1024:32768;
    buffer_t buf={.cap=capacity,.data=heap_caps_malloc(capacity+1,RAM)};
    if(!buf.data){*status=-1;return NULL;}
    esp_http_client_config_t config={
        .url=url,.method=body?HTTP_METHOD_POST:HTTP_METHOD_GET,
        .timeout_ms=body?65000:12000,.crt_bundle_attach=esp_crt_bundle_attach,
        .max_authorization_retries=-1,.disable_auto_redirect=true,
        .event_handler=collect,.user_data=&buf,.buffer_size=2048
    };
    esp_http_client_handle_t c=esp_http_client_init(&config);
    if(c){
        char auth[KEY_SIZE+8];
        bool ok=true;
        if(key){
            snprintf(auth,sizeof auth,"Bearer %s",key);
            ok=esp_http_client_set_header(c,"Authorization",auth)==ESP_OK;
            wipe(auth,sizeof auth);
        }
        if(body)ok=ok && esp_http_client_set_header(c,"Content-Type","application/json")==ESP_OK &&
            esp_http_client_set_post_field(c,body,strlen(body))==ESP_OK;
        if(ok){
            esp_err_t err=esp_http_client_perform(c);
            int code=esp_http_client_get_status_code(c);
            /* ESP-IDF treats 401 without a challenge as a transport error.
             * Keep the HTTP rejection, never accept an incomplete success. */
            if(err==ESP_OK || (code>=400 && code<=599))*status=code;
        }
        esp_http_client_cleanup(c);
    }
    if(buf.len>capacity)*status=-2;
    if(*status!=200){free(buf.data);return NULL;}
    buf.data[buf.len]=0;
    return buf.data;
}

static const char *error_message(int status)
{
    switch(status){
    case -1:return "Memoria insufficiente";
    case -2:return "Risposta troppo grande";
    case 0:return "Verifica Wi-Fi e Internet";
    case 401:case 403:return "Controlla la chiave OpenRouter";
    case 402:return "Credito OpenRouter esaurito";
    case 429:return "Limite OpenRouter raggiunto";
    case 404:return "Modello non disponibile";
    default:return "Risposta non disponibile";
    }
}

static cJSON *item(cJSON *json,const char *name){return cJSON_GetObjectItemCaseSensitive(json,name);}
static const char *field(cJSON *json,const char *name){return cJSON_GetStringValue(item(json,name));}

static int check_key(const char *key)
{
    int status;
    char *raw=request(ROUTER "key",key,NULL,false,&status);
    if(raw){
        cJSON *json=cJSON_Parse(raw);
        if(!cJSON_IsObject(item(json,"data")))status=502;
        cJSON_Delete(json);
        free(raw);
    }
    return status;
}

/* The recorder supplies little-endian 16 kHz mono PCM. Encode the WAV
 * straight into the JSON body so no second copy of the base64 is needed. */
static char *audio_body(const model_t *model,job_t *job)
{
    if(job->len>480000 || job->len<2 || job->len%2)return NULL;
    const char *fmt=model->audio?
        "{\"model\":\"%s\",\"max_tokens\":800,\"messages\":[{\"role\":\"user\",\"content\":["
        "{\"type\":\"text\",\"text\":\"Rispondi brevemente alla domanda nella lingua della nota.\"},"
        "{\"type\":\"input_audio\",\"input_audio\":{\"format\":\"wav\",\"data\":\"":
        "{\"model\":\"%s\",\"input_audio\":{\"format\":\"wav\",\"data\":\"";
    const char *tail=model->audio?"\"}}]}]}":"\"}}";
    size_t wav_size=job->len+44;
    unsigned char *wav=heap_caps_realloc(job->input,wav_size,RAM);
    if(!wav)return NULL;
    job->input=(char *)wav;
    memmove(wav+44,wav,job->len);
    memcpy(wav,"RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x01\0\x80\x3e\0\0\0\x7d\0\0\x02\0\x10\0data\0\0\0\0",44);
    uint32_t n=job->len;
    memcpy(wav+40,&n,4);
    n+=36;
    memcpy(wav+4,&n,4);
    size_t cap=4*((wav_size+2)/3)+1;
    char *body=heap_caps_malloc(cap+640,RAM);
    if(!body)return NULL;
    int start=snprintf(body,600,fmt,model->audio?model->id:"openai/whisper-1");
    size_t written;
    if(start<0 || start>=600 || mbedtls_base64_encode((unsigned char *)body+start,cap,&written,wav,wav_size)){
        free(body);return NULL;
    }
    strcpy(body+start+written,tail);
    free(wav);
    job->input=NULL;
    return body;
}

static char *text_body(const model_t *m,const char *input)
{
    cJSON *body=cJSON_CreateObject();
    char *data=NULL;
    if(!body || !cJSON_AddStringToObject(body,"model",m->id))goto done;
    if(m->image){
        if(!cJSON_AddStringToObject(body,"prompt",input) ||
           !cJSON_AddStringToObject(body,"aspect_ratio","1:1") ||
           !cJSON_AddStringToObject(body,"output_format","jpeg") ||
           !cJSON_AddNumberToObject(body,"output_compression",75) ||
           !cJSON_AddStringToObject(body,"response_format","b64_json"))goto done;
    }else{
        cJSON *messages=cJSON_AddArrayToObject(body,"messages");
        if(!messages || !cJSON_AddNumberToObject(body,"max_tokens",1200))goto done;
        for(int i=0;i<2;i++){
            cJSON *msg=cJSON_CreateObject();
            if(!msg || !cJSON_AddItemToArray(messages,msg)){cJSON_Delete(msg);goto done;}
            if(!cJSON_AddStringToObject(msg,"role",i?"user":"system") ||
               !cJSON_AddStringToObject(msg,"content",i?input:m->prompt))goto done;
        }
    }
    data=cJSON_PrintUnformatted(body);
done:
    cJSON_Delete(body);
    return data;
}

/* The S3 ROM decoder avoids reserving 6 KiB of instruction RAM during
 * normal avatar playback. Downsample each decoded block into a single tile. */
typedef struct { const BYTE *data; size_t left; uint8_t *pixels; } picture_t;
#define PICTURE_EDGE 384
static UINT jpeg_input(JDEC *d,BYTE *dst,UINT n)
{
    picture_t *pic=d->device;
    if(n>pic->left)n=pic->left;
    if(dst)memcpy(dst,pic->data,n);
    pic->data+=n;
    pic->left-=n;
    return n;
}
static UINT jpeg_block(JDEC *d,void *block,JRECT *area)
{
    picture_t *pic=d->device;
    const uint8_t *rgb=block;
    if(area->right>=d->width || area->bottom>=d->height)return 0;
    for(unsigned y=area->top;y<=area->bottom;y++){
        unsigned row=y*PICTURE_EDGE/d->height;
        for(unsigned x=area->left;x<=area->right;x++,rgb+=3){
            unsigned col=x*PICTURE_EDGE/d->width;
            uint8_t *p=pic->pixels+2*(row*PICTURE_EDGE+col);
            p[0]=(rgb[0]&0xf8)|(rgb[1]>>5);
            p[1]=((rgb[1]&0x1c)<<3)|(rgb[2]>>3);
        }
    }
    return 1;
}

static size_t decode_jpeg(char *raw)
{
    /* Do not duplicate the large base64 string in a JSON tree on the S3. */
    char *p=strstr(raw,"\"b64_json\"");
    if(!p || !(p=strchr(p+10,':')) || !(p=strchr(p+1,'"')))return false;
    char *end=strchr(++p,'"');
    if(!end || end-p<32)return false;
    size_t size=0;
    for(char *s=p;s<end;s++){
        if(*s=='\\' && s+1<end && s[1]=='/')++s;
        p[size++]=*s;
    }
    size_t decoded=0;
    if(mbedtls_base64_decode((unsigned char *)raw,size,&decoded,(unsigned char *)p,size)!=0)return false;
    return decoded>=4 && (uint8_t)raw[0]==0xff && (uint8_t)raw[1]==0xd8 ? decoded : 0;
}

static bool display_jpeg(const void *raw,size_t decoded,uint32_t id)
{
    picture_t pic={.data=raw,.left=decoded};
    JDEC decoder={0};
    void *work=heap_caps_malloc(8192,RAM);
    bool ok=work && jd_prepare(&decoder,jpeg_input,work,8192,&pic)==JDR_OK &&
        decoder.width==decoder.height && decoder.width>=PICTURE_EDGE && decoder.width<=3072;
    if(ok){
        pic.pixels=heap_caps_calloc(PICTURE_EDGE*PICTURE_EDGE,2,RAM);
        ok=pic.pixels && jd_decomp(&decoder,jpeg_block,0)==JDR_OK &&
           muse_ui_image_draw(41,41,PICTURE_EDGE,PICTURE_EDGE,(uint16_t *)pic.pixels);
        if(ok){displayed_photo=id;muse_ui_image_done();muse_ui_image_hide_after(60000);}
        free(pic.pixels);
    }
    free(work);
    return ok;
}

static void respond(job_t *job,const char *text,bool ok)
{
    if(job->owner!=generation)return;
    if(job->action==TEXT){
        if(ok){
            muse_hatch_console("final",text,"\"msg\":0");
            muse_hatch_console("done",NULL,"\"messages\":1,\"complete\":true");
        }else muse_hatch_console("error",text,NULL);
    }
    if (ok && models[job->index].image) {
        muse_state_set_caption("%s", text);
        pod_reply_show(NULL);
    } else pod_reply_show(text);
}

static void infer(job_t *job,const char *key)
{
    const model_t *m=&models[job->index];
    bool audio=job->action==VOICE;
    char *body=audio?audio_body(m,job):text_body(m,job->input);
    if(!body){respond(job,error_message(-1),false);return;}
    int status;
    if(audio && !m->audio){
        muse_state_set_caption("Trascrizione...");
        char *raw=request(ROUTER "audio/transcriptions",key,body,false,&status);
        free(body);
        cJSON *transcript=raw?cJSON_Parse(raw):NULL;
        free(raw);
        const char *input=field(transcript,"text");
        body=input && *input?text_body(m,input):NULL;
        if(body)job->input=strdup(input);
        cJSON_Delete(transcript);
        if(!body){respond(job,status==200?"Nota non riconosciuta":error_message(status),false);return;}
        muse_state_set_caption("%s...",m->name);
        audio=false;
    }
    if(job->owner!=generation){if(audio)free(body);else cJSON_free(body);return;}
    char *raw=request(m->image?ROUTER "images/generations":ROUTER "chat/completions",key,body,m->image,&status);
    if(audio)free(body);else cJSON_free(body);
    if(!raw){respond(job,error_message(status),false);return;}
    if(m->image){
        size_t size=decode_jpeg(raw);
        uint32_t id=size?remember_turn(job,"Immagine salvata. Tocca qui per riaprirla.",raw,size):0;
        bool ok=size && job->owner==generation && display_jpeg(raw,size,id);
        respond(job,ok?(id?"Immagine in Cronologia":"Solo anteprima. Spazio insufficiente"):
                id?"JPEG salvato, anteprima non disponibile":"Immagine non visualizzabile",ok);
    }else{
        cJSON *json=cJSON_Parse(raw);
        cJSON *first=cJSON_GetArrayItem(item(json,"choices"),0);
        const char *reply=field(item(first,"message"),"content");
        bool ok=reply && *reply;
        if(ok && !remember_turn(job,reply,NULL,0))notice="Cronologia non salvata";
        respond(job,ok?reply:"Risposta vuota",ok);
        cJSON_Delete(json);
    }
    free(raw);
}

static void usb_result(bool ok,int status)
{
    printf("@pod {\"direct\":true,\"lua\":1,\"ok\":%s,\"status\":%d,\"key\":%s,\"models\":%d,\"tone\":%d}\n",
           ok?"true":"false",status,configured?"true":"false",COUNT-1,pod_tone_get());
    fflush(stdout);
}

static void worker(void *arg)
{
    job_t *job=arg;
    char key[KEY_SIZE]={0};
    bool has_key=read_key(key);
    bool ok=false;
    int status=0;
    switch(job->action){
    case READ_SAVED:
        load_saved(job);
        break;
    case REOPEN:
        if(!read_picture(job))notice="Immagine non disponibile";
        break;
    case EXPORT_JPEG:
        ok=read_picture(job);
        usb_result(ok,ok?200:404);
        break;
    case REMOVE:
        ok=set_value(NULL,NULL);
        if(ok){configured=false;selected=0;muted=false;++generation;}
        usb_result(ok,ok?200:500);
        break;
    case PROVISION:
        if(muse_wifi_connected())status=check_key(job->input);
        if(status==200 && job->owner==generation){
            ok=set_value("key",job->input);
            if(job->owner!=generation){set_value(NULL,NULL);ok=false;}
            if(ok){configured=true;++generation;}
        }
        usb_result(ok,status);
        break;
    case TEST:
    case CHECK:
        if(muse_wifi_connected())status=check_key(has_key?key:NULL);
        ok=has_key?status==200:status==401;
        notice=ok?(has_key?"Chiave verificata":"Connesso. Manca la chiave"):error_message(status);
        ++revision;
        if(job->action==TEST)usb_result(ok,status);
        break;
    case TEXT:
    case VOICE:
        if(!has_key || job->owner!=generation || !muse_wifi_connected())
            respond(job,has_key?"Verifica Wi-Fi":"Configura la chiave via USB",false);
        else {
            muse_state_set_caption("%s...",models[job->index].name);
            pod_reply_show("");
            infer(job,key);
            if(job->owner!=generation)pod_reply_show(NULL);
        }
        break;
    }
    wipe(key,sizeof key);
    if(job->input && job->action==PROVISION)wipe(job->input,strlen(job->input));
    free(job->input);
    free(job);
    busy=false;
    vTaskDeleteWithCaps(NULL);
}

static bool start(action_t action,char *input,size_t len,int index,unsigned owner)
{
    if(!atomic_exchange(&busy,true)){
        job_t *job=malloc(sizeof *job);
        if(job){
            *job=(job_t){.action=action,.input=input,.len=len,.index=index,.owner=owner};
            if(xTaskCreateWithCaps(worker,"pod_router",16384,job,2,NULL,RAM)==pdPASS)return true;
            free(job);
        }
        busy=false;
    }
    if(action==PROVISION && input)wipe(input,strlen(input));
    free(input);
    return false;
}

void pod_cloud_text(char *text)
{
    if(pod_models_sync()){
        unsigned owner=generation;
        int i=selected;
        if(!i){muse_hatch_text_turn(text);return;}
        if(start(TEXT,text,0,i,owner))return;
    }else free(text);
    muse_hatch_console("error","POD occupato",NULL);
}

bool pod_submit_audio(int16_t *samples,size_t frames,const char *voice,unsigned owner)
{
    int i=find_model(voice);
    if(i<=0 || owner!=generation || i!=selected || muted || frames>240000){free(samples);return false;}
    return start(VOICE,(char *)samples,frames*2,i,owner);
}

bool pod_saved_start(void)
{
    if(busy)return false;
    saved_count=-1;
    return start(READ_SAVED,NULL,0,0,generation);
}
int pod_saved_poll(pod_message_t **out)
{
    int n=saved_count;
    if(n>=0)*out=atomic_exchange(&saved_rows,NULL);
    return n>0 && !*out?0:n;
}
bool pod_reopen(uint32_t id){return start(REOPEN,NULL,id,0,generation);}
bool pod_cloud_check(void){return start(CHECK,NULL,0,0,generation);}
unsigned pod_cloud_screen(char *out,size_t cap)
{
    unsigned v=revision;
    snprintf(out,cap,"%s\n%s\n%s",models[selected].name,configured?"OpenRouter diretto":"Chiave assente",notice);
    return v;
}

bool pod_cloud_wired(const char *line)
{
    if(strncmp(line,"pod.",4))return false;
    if(!pod_models_sync()){usb_result(false,409);return true;}
    if(!strcmp(line,"pod.direct"))usb_result(true,200);
    else if(!strncmp(line,"pod.lua.",8)){
        int rc=(busy || muse_voice_in_call() || muse_passcode_ui_locked_face())?409:pod_lua_usb(line+8);
        usb_result(rc==200,rc);
    }
    else if(!strcmp(line,"pod.photo")){
        uint32_t id=displayed_photo;
        if(!id || muse_state_asleep() || muse_passcode_ui_locked_face())usb_result(false,404);
        else if(!start(EXPORT_JPEG,NULL,id,0,generation))usb_result(false,409);
    }
    else if(!strcmp(line,"pod.preview")){
        if(busy || muse_state_mode(NULL)!=MUSE_MODE_IDLE)usb_result(false,409);
        else {
            pod_reply_show("Il momento migliore per osservare le stelle arriva quando il cielo diventa buio. "
                           "Scegli un luogo lontano dalle luci dei lampioni e lascia che gli occhi si abituino "
                           "al buio per qualche minuto. Cerca il Grande Carro e segui la linea che unisce "
                           "le due stelle sul bordo esterno del carro. Prolungandola per cinque volte "
                           "troverai la Stella Polare. Ora sei rivolto a nord e alle tue spalle hai il sud.");
            usb_result(true,200);
        }
    }
    else if(!strcmp(line,"pod.test")){
        if(!start(TEST,NULL,0,0,generation))usb_result(false,409);
    }else if(!strcmp(line,"pod.remove")){
        if(!start(REMOVE,NULL,0,0,generation))usb_result(false,409);
    }else if(!strncmp(line,"pod.key=",8)){
        const char *value=line+8;
        size_t n=strlen(value);
        if(n<26 || n>226 || strncmp(value,"sk-or-",6) ||
           strspn(value,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_")!=n){
            usb_result(false,400);
        }else{
            char *copy=strdup(value);
            if(!copy || !start(PROVISION,copy,n,0,generation))usb_result(false,409);
        }
    }else usb_result(false,400);
    return true;
}
