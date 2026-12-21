/* Storage for the standalone client. All file I/O runs on the router worker. */
#include "muse_avatar.h"
#include "muse_console.h"
#include "muse_passcode_ui.h"
#include "esp_random.h"
#include <sys/time.h>
#define POD_MESSAGES_ONLY
#include "pod_history_page.h"
#include "pod_archive.h"
static atomic_uint displayed_photo;
static _Atomic(pod_message_t *) saved_rows;
static atomic_int saved_count=-1;

void pod_photo_closed(void){displayed_photo=0;}

static void archive_forget(void)
{
    displayed_photo=0;
    nvs_handle_t h;
    if(nvs_open("pod_chat",NVS_READWRITE,&h)==ESP_OK){
        nvs_erase_all(h);
        nvs_commit(h);
        nvs_close(h);
    }
    free(atomic_exchange(&saved_rows,NULL));
}

/* The local archive survives key rotation. Account forget drops the owner
 * tag as well as the SDK's files partition. */
static uint32_t archive_owner(bool create)
{
    nvs_handle_t h;
    if(nvs_open("pod_chat",create?NVS_READWRITE:NVS_READONLY,&h)!=ESP_OK)return 0;
    uint32_t id=0;
    if(nvs_get_u32(h,"owner",&id)==ESP_ERR_NVS_NOT_FOUND && create){
        id=esp_random()|1;
        if(nvs_set_u32(h,"owner",id)!=ESP_OK || nvs_commit(h)!=ESP_OK)id=0;
    }
    nvs_close(h);
    return id;
}

static uint32_t remember_turn(job_t *job,const char *answer,const void *jpeg,size_t size)
{
    if(job->owner!=generation || !muse_avatar_files_space(size+16384+(size?512:64)*1024))return 0;
    const model_t *m=&models[job->index];
    char provider[48];
    const char *brand=!strncmp(m->id,"google/",7)?"Google":!strncmp(m->id,"openai/",7)?"OpenAI":
        m->image?"BFL":"";
    snprintf(provider,sizeof provider,"%s%s%s",brand,*brand?" / ":"",m->name);
    struct timeval tv;
    gettimeofday(&tv,NULL);
    int64_t at=tv.tv_sec>1600000000?(int64_t)tv.tv_sec*1000+tv.tv_usec/1000:router_time;
    uint32_t owner=archive_owner(true);
    if(job->owner!=generation)return 0;
    return saved_write(owner,at,provider,job->input?job->input:"Nota vocale",answer,jpeg,size);
}

static void load_saved(job_t *job)
{
    pod_message_t *rows=NULL;
    uint32_t owner=archive_owner(false);
    int n=0;
    if(owner && muse_avatar_files_mount()){
        rows=heap_caps_calloc(POD_SAVED_ROWS,sizeof *rows,RAM);
        if(rows)n=saved_read(owner,rows);
    }
    if(job->owner!=generation || !n){free(rows);rows=NULL;n=0;}
    free(atomic_exchange(&saved_rows,rows));
    saved_count=n;
}

static bool display_jpeg(const void *raw,size_t decoded,uint32_t id);
static bool read_picture(const job_t *job)
{
    if(!job->len || job->owner!=generation || muse_passcode_ui_locked_face() ||
       !muse_avatar_files_mount())return false;
    size_t size=0;
    FILE *f=saved_jpeg(archive_owner(false),job->len,&size);
    if(!f)return false;
    bool ok=false;
    if(job->action==REOPEN){
        void *bytes=heap_caps_malloc(size,RAM);
        ok=bytes && fread(bytes,1,size,f)==size && job->owner==generation &&
           !muse_passcode_ui_locked_face() && display_jpeg(bytes,size,job->len);
        free(bytes);
    }else{
        /* Only the JPEG currently open on an unlocked POD can go to USB. */
        unsigned char bytes[144];
        char line[230];
        size_t sent=0;
        while(sent<size && job->owner==generation && displayed_photo==job->len &&
              !muse_state_asleep() && !muse_passcode_ui_locked_face()){
            size_t n=size-sent<sizeof bytes?size-sent:sizeof bytes,encoded;
            if(fread(bytes,1,n,f)!=n)break;
            int prefix=snprintf(line,sizeof line,"\n@photo %u ",(unsigned)sent);
            if(mbedtls_base64_encode((unsigned char *)line+prefix,sizeof line-prefix-1,&encoded,bytes,n))break;
            line[prefix+encoded]='\n';
            if(!muse_console_write(line,prefix+encoded+1))break;
            sent+=n;
        }
        ok=sent==size;
    }
    fclose(f);
    return ok;
}
