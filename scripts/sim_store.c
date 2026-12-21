/* SDL runs Lua on its own frame clock. Network and filesystem changes run on
 * a worker just as they do on the POD, so swipes keep working while loading. */
#include <stdatomic.h>
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/file.h>
#include <time.h>
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "esp_err.h"
#include "muse_settings.h"
#include "pod_lua_vm.h"
#include "pod_tone_api.h"

#define RAM (MALLOC_CAP_8BIT|MALLOC_CAP_SPIRAM)
static const char *const paths[]={".pod1.lua",".pod2.lua",".pod3.lua"};
static unsigned owner;
static unsigned esp_random(void){return (unsigned)clock() ^ (unsigned)time(NULL);}
#include "pod_store_io.h"

static void *worker(void *ctx)
{
    shop_job_t *j=ctx;
    /* Multiple browser windows share this virtual POD. */
    FILE *lock=fopen(".store.lock","a");
    if(lock && !flock(fileno(lock),LOCK_EX)){
        if(j->op==STORE_ADD)store_scan(j);
        store_process(j);
    }else j->code=500;
    if(lock)fclose(lock);
    store_busy=false;
    return NULL;
}
bool store_start(shop_job_t *j)
{
    if(atomic_exchange(&store_busy,true))return false;
    pthread_t thread;
    if(pthread_create(&thread,NULL,worker,j)){
        store_busy=false;
        return false;
    }
    pthread_detach(thread);
    return true;
}

static struct {
    pod_vm_t vm;
    pod_lua_view_t view;
    char id[16];
    struct {int event,x,y;} events[8];
    int count,code;
    unsigned checkpoint;
    unsigned start;
    bool initial;
} player;
static unsigned now_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return (unsigned)(t.tv_sec*1000u+t.tv_nsec/1000000);
}
void pod_lua_close(void)
{
    if(player.code==200)game_save(&player.vm,player.id);
    app_end(&player.vm);
    memset(&player,0,sizeof player);
}
void pod_lua_open(const listing_t *row,uint16_t *spare)
{
    pod_lua_close();
    free(spare);
    memcpy(player.id,row->info.id,sizeof player.id);
    app_info_t *a=read_package(row);
    player.code=a?app_start(&player.vm,a,&player.view,false):422;
    player.initial=true;
    player.start=player.checkpoint=now_ms();
    free(a);
}
void pod_store_tilt(int x,int y)
{
    player.vm.draw.ax=x;
    player.vm.draw.ay=y;
}
void pod_lua_press(int event,int x,int y)
{
    if(event==5 && player.count && player.events[player.count-1].event==5)player.count--;
    if(player.count<8){
        int i=player.count++;
        player.events[i].event=event;
        player.events[i].x=x;player.events[i].y=y;
    }
}
bool pod_lua_poll(pod_lua_view_t *view,uint16_t **front)
{
    game_draw_t *draw=&player.vm.draw;
    int event=0;
    if(player.count && !player.initial){
        event=player.events[0].event;
        draw->x=player.events[0].x;draw->y=player.events[0].y;
        player.count--;
        memmove(player.events,player.events+1,player.count*sizeof player.events[0]);
    }
    if(!player.initial && player.code==200){
        player.code=vm_frame(&player.vm,event,(int)(now_ms()-player.start),&player.view);
        if(player.code==200 && now_ms()-player.checkpoint>=30000){
            game_save(&player.vm,player.id);player.checkpoint=now_ms();
        }
    }
    player.initial=false;
    if(player.code!=200){
        *view=(pod_lua_view_t){.title="App sospesa",.value="Errore",.note="Prova a reinstallare"};
        return true;
    }
    *view=player.view;
    int action=draw->action;
    if((action==SET_LEVEL && (event==1 || event==2)) || (action==SET_TONE && event==2) ||
       (action==PREVIEW && event==1) || action==CHIRP || action==AWAKE || action==7){
        view->action=action;
        view->param=draw->param;
    }
    if(*front && draw->frame){
        uint16_t *old=*front;
        *front=draw->frame;
        draw->frame=old;
    }
    return true;
}
void pod_local_active(bool active){(void)active;}
bool pod_voice_toggle(void){return false;}
int pod_tone_get(void)
{
    FILE *f=fopen(".tone","rb");
    if(!f)return 0;
    int tone=fgetc(f);
    fclose(f);
    return tone>=0 && tone<POD_TONES?tone:0;
}
bool pod_tone_save(int tone)
{
    if(tone<0 || tone>=POD_TONES)return false;
    FILE *f=fopen(".tone","wb");
    if(!f)return false;
    int rc=fputc(tone,f);
    return !fclose(f) && rc==tone;
}
bool pod_tone_preview(int tone){(void)tone;return false;}
extern void pod_sim_note(int note);
void pod_game_note(int note){pod_sim_note(note);}
void pod_tone_cancel(void){}
int pod_tone_preview_status(void){return 0;}
