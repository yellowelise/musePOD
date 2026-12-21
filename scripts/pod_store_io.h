/* Called only by the store worker or the application worker. No device identifiers. */
#include <dirent.h>
#include <sys/stat.h>
#define SHOP_URL "https://store-pod.pubblica.app/v1/"
#define APP_TMP STORE_FOLDER "/.pending"
static atomic_bool store_busy;
#ifdef POD_SIM_STORE
#include "sim_store_io.h"
#else
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "psa/crypto.h"
#include "muse_wifi.h"
extern esp_err_t esp_littlefs_info(const char *,size_t *,size_t *);

static bool checksum(const void *p,size_t n,const uint8_t expected[32])
{
    uint8_t digest[32];
    size_t written=0;
    return psa_crypto_init()==PSA_SUCCESS && psa_hash_compute(PSA_ALG_SHA_256,p,n,digest,sizeof digest,&written)==PSA_SUCCESS &&
           written==32 && !memcmp(digest,expected,32);
}
static size_t download(const char *url,void *target,size_t capacity)
{
    if(!muse_wifi_connected())return 0;
    esp_http_client_config_t config={
        .url=url,.method=HTTP_METHOD_GET,.timeout_ms=14000,.buffer_size=2048,
        .crt_bundle_attach=esp_crt_bundle_attach,.disable_auto_redirect=true,.max_authorization_retries=-1
    };
    esp_http_client_handle_t c=esp_http_client_init(&config);
    if(!c)return 0;
    size_t n=0;
    if(esp_http_client_open(c,0)==ESP_OK){
        int64_t len=esp_http_client_fetch_headers(c);
        if(esp_http_client_get_status_code(c)==200 && len>0 && len<=capacity){
            int64_t until=esp_timer_get_time()+22000000;
            while(n<(size_t)len && esp_timer_get_time()<until){
                int got=esp_http_client_read(c,(char *)target+n,len-n);
                if(got<=0)break;
                n+=got;
            }
            if(n!=len)n=0;
        }
    }
    esp_http_client_cleanup(c);
    return n;
}
#endif
static bool is_game(const app_info_t *a){return a->category && strcmp(a->id,"ritmo");}
static void app_path(const app_info_t *a,char path[64])
{
    snprintf(path,64,STORE_FOLDER "/%s.pod",a->id);
}
static int usb_slot(const char *id)
{
    return !strncmp(id,"usb-",4) && id[4]>='1' && id[4]<='3' && !id[5]?id[4]-'1':-1;
}
static void store_scan(shop_job_t *j)
{
    inventory_t *inv=&j->local;
    inv->count=0;
    if(!j->browsing)memset(j->illustrated,0,sizeof j->illustrated);
    j->app_bytes=0;
    size_t total=0,used=0;
    bool valid=esp_littlefs_info("files",&total,&used)==ESP_OK;
    store_space(j,valid,total,used);
    for(int i=0;i<3;i++){
        struct stat st;
        if(!stat(paths[i],&st) && st.st_size>0 && st.st_size<=APP_BYTES){
            listing_t *row=&inv->items[inv->count++];
            *row=(listing_t){0};
            snprintf(row->info.id,16,"usb-%d",i+1);
            snprintf(row->info.title,24,"App USB %d",i+1);
            strcpy(row->info.summary,"Script personale trasferito via USB.");
            row->info.size=(unsigned)st.st_size;
            j->app_bytes+=row->info.size;
        }
    }
    DIR *d=opendir(STORE_FOLDER);
    if(!d)return;
    struct dirent *entry;
    while((entry=readdir(d))){
        size_t n=strlen(entry->d_name);
        if(n>=5 && n<=19 && !strcmp(entry->d_name+n-4,".sav")){
            j->app_bytes+=16*sizeof(int32_t);
            continue;
        }
        if(n<5 || n>19 || strcmp(entry->d_name+n-4,".pod"))continue;
        char path[64],id[16]={0};
        memcpy(id,entry->d_name,n-4);
        snprintf(path,sizeof path,STORE_FOLDER "/%s.pod",id);
        FILE *f=fopen(path,"rb");
        if(!f)continue;
        listing_t row;
        bool ok=fread(&row,1,sizeof row,f)==sizeof row && app_ok(&row.info) &&
                !strcmp(id,row.info.id) && !fseek(f,0,SEEK_END) && ftell(f)==sizeof row+row.info.size;
        fclose(f);
        if(ok){
            j->app_bytes+=sizeof row+row.info.size;
            if(inv->count<CATALOG_MAX)inv->items[inv->count++]=row;
        }
    }
    closedir(d);
}
/* Scan small headers for storage accounting, then read artwork on demand. */
static int store_local_page(shop_job_t *j,int target)
{
    if(!j->loaded){
        j->total=0;
        for(int i=0;i<j->local.count;i++)
            if(store_matches(&j->local.items[i].info,j->group))j->indices[j->total++]=i;
    }
    uint8_t *buf=heap_caps_malloc(COVER_MAX,RAM);
    if(!buf)return 503;
    while(j->loaded<target && j->loaded<j->total){
        int k=j->indices[j->loaded++];
        app_info_t *a=&j->local.items[k].info;
        if(usb_slot(a->id)>=0)continue;
        char path[64];app_path(a,path);
        FILE *f=fopen(path,"rb");
        if(!f)continue;
        size_t prefix=sizeof(listing_t)+sizeof(*a)+a->code;
        size_t size=a->size-sizeof(*a)-a->code;
        if(size>COVER_MAX)size=COVER_MAX;
        j->illustrated[k]=!fseek(f,prefix,SEEK_SET) && fread(buf,1,size,f)==size &&
            store_cover(j->covers[k],buf,size,true);
        fclose(f);
    }
    free(buf);
    return 200;
}
static int store_fetch(shop_job_t *j)
{
    char url[96];
    snprintf(url,sizeof url,SHOP_URL "p%d-%d.pod",j->group,j->remote.count/PAGE_ROWS);
    uint8_t *buf=heap_caps_malloc(PAGE_MAX_BYTES,RAM);
    if(!buf)return 503;
    size_t n=download(url,buf,PAGE_MAX_BYTES);
    int status=owner!=j->owner?409:n?store_page(j,buf,n):502;
    free(buf);
    return status;
}
static bool package_ok(const listing_t *row,const app_info_t *a)
{
    return !memcmp(&row->info,a,sizeof *a) && app_ok(a) &&
           checksum(a,a->size,row->digest) && app_unpack(a,NULL);
}
static app_info_t *read_package(const listing_t *row)
{
    if(!app_ok(&row->info))return NULL;
    char path[64];app_path(&row->info,path);
    FILE *f=fopen(path,"rb");
    if(!f)return NULL;
    size_t n=row->info.size;
    app_info_t *a=heap_caps_malloc(n,RAM);
    bool ok=a && !fseek(f,sizeof *row,SEEK_SET) && fread(a,1,n,f)==n && package_ok(row,a);
    fclose(f);
    if(!ok){free(a);a=NULL;}
    return a;
}
/* Game saves are private to the package ID. No Lua-controlled paths. */
static void game_save(pod_vm_t *vm,const char *id)
{
    game_draw_t *g=&vm->draw;
    if(!g->dirty || !g->frame || g->art_count!=ART2_PX)return;
    char path[64];
    snprintf(path,sizeof path,STORE_FOLDER "/%s.sav",id);
    const char *tmp=STORE_FOLDER "/.save";
    FILE *f=fopen(tmp,"wb");
    if(!f)return;
    bool ok=fwrite(g->saved,1,sizeof g->saved,f)==sizeof g->saved;
    if(!fclose(f) && ok && !rename(tmp,path))g->dirty=false;
    else unlink(tmp);
}
static int app_start(pod_vm_t *vm,const app_info_t *a,pod_lua_view_t *view,bool test)
{
    game_draw_t draw={.random=esp_random(),.art_count=a->art};
    draw.art=heap_caps_malloc(a->art*2,RAM);
    if(is_game(a))draw.frame=heap_caps_malloc(GAME_PX*2,RAM);
    if(!draw.art || (is_game(a) && !draw.frame) || !app_unpack(a,draw.art)){
        free(draw.frame);free(draw.art);return 503;
    }
    draw.voice=!strcmp(a->id,"voce");
    draw.volume_app=!strcmp(a->id,"volume");
    draw.clock=!strcmp(a->id,"timer") || !strcmp(a->id,"cronometro") || !strcmp(a->id,"focus");
    if(!test){
        if(draw.art_count==ART2_PX){
            char path[64];
            snprintf(path,sizeof path,STORE_FOLDER "/%s.sav",a->id);
            FILE *f=fopen(path,"rb");
            if(f){
                if(fread(draw.saved,1,sizeof draw.saved,f)!=sizeof draw.saved)
                    memset(draw.saved,0,sizeof draw.saved);
                fclose(f);
            }
        }
        draw.tone=pod_tone_get();
        draw.volume=muse_settings_volume();
    }
    return vm_open(vm,(const char *)(a+1),a->code,view,draw);
}
static void app_end(pod_vm_t *vm)
{
    vm_stop(vm);
    free(vm->draw.frame);free(vm->draw.art);
    vm->draw.frame=vm->draw.art=NULL;
}
static int store_install(shop_job_t *j)
{
    listing_t *row=&j->choice;
    if(!app_ok(&row->info))return 400;
    if(app_find(&j->local,row->info.id)<0 && j->local.count>=CATALOG_MAX)return 507;
    size_t size=row->info.size;
    if(!muse_avatar_files_space(size+sizeof *row+STORE_RESERVE_BYTES))return 507;
    char url[144]=SHOP_URL;
    size_t off=strlen(url);
    for(int i=0;i<32;i++)snprintf(url+off+2*i,3,"%02x",row->digest[i]);
    strcat(url,".pod");
    app_info_t *a=heap_caps_malloc(size,RAM);
    if(!a)return 503;
    int code=502;
    if(download(url,a,size)==size){
        code=422;
        if(package_ok(row,a)){
            pod_vm_t vm={0};
            pod_lua_view_t view;
            code=app_start(&vm,a,&view,true);
            if(code==200)code=vm_frame(&vm,0,50,&view);
            app_end(&vm);
        }
    }
    if(code==200 && owner==j->owner && muse_avatar_files_mount()){
        mkdir(STORE_FOLDER,0700);
        char path[64];app_path(a,path);
        FILE *f=fopen(APP_TMP,"wb");
        code=500;
        if(f){
            bool ok=fwrite(row,1,sizeof *row,f)==sizeof *row && fwrite(a,1,size,f)==size;
            if(!fclose(f) && ok && owner==j->owner && !rename(APP_TMP,path))code=200;
            else unlink(APP_TMP);
        }
    }else if(code==200)code=409;
    free(a);
    return code;
}
static void store_process(shop_job_t *j)
{
    int op=j->op,code=500;
    if(muse_avatar_files_mount() && owner==j->owner){
        if(op==STORE_SCAN)code=200;
        if(op==STORE_FETCH)j->remote.count=j->loaded=0;
        if(op==STORE_FETCH || op==STORE_MORE)
            code=j->browsing?store_fetch(j):store_local_page(j,j->loaded+PAGE_ROWS);
        if(op==STORE_ADD)code=store_install(j);
        if(op==STORE_REMOVE){
            int slot=usb_slot(j->choice.info.id);
            char path[64];app_path(&j->choice.info,path);
            if(slot>=0 || app_ok(&j->choice.info))code=unlink(slot>=0?paths[slot]:path)?500:200;
            if(code==200 && slot<0){
                snprintf(path,sizeof path,STORE_FOLDER "/%s.sav",j->choice.info.id);
                unlink(path);
            }
        }
        if(owner!=j->owner)code=409;
        else if(op!=STORE_MORE){
            store_scan(j);
            if(!j->browsing && code==200){
                int target=op==STORE_REMOVE?j->loaded:PAGE_ROWS;
                j->loaded=0;
                code=store_local_page(j,target);
            }
        }
    }
    int covers=0;
    for(int k=0;k<(j->browsing?j->remote.count:j->local.count);k++)covers+=j->illustrated[k];
    ESP_LOGI("pod.store","op=%d status=%d installed=%d listed=%d free=%u used=%u bytes=%u covers=%d loaded=%d total=%d",
        op,code,j->local.count,j->remote.count,j->free_kib,store_used_kib(j),j->app_bytes,covers,j->loaded,j->total);
    j->code=code;
}
#ifndef POD_SIM_STORE
static void store_work(void *ctx)
{
    store_process(ctx);
    store_busy=false;
    vTaskDeleteWithCaps(NULL);
}
bool store_start(shop_job_t *j)
{
    if(atomic_exchange(&store_busy,true))return false;
    j->owner=owner;
    if(xTaskCreateWithCaps(store_work,"pod_store",32768,j,2,NULL,RAM)==pdPASS)return true;
    store_busy=false;
    return false;
}
#endif
bool store_ready(void){return !store_busy;}
