/* One interpreter per visit. Lua never runs in LVGL, in the audio path or on boot. */
#include <stdatomic.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_attr.h"
#include "muse_avatar.h"
#include "pod_lua_vm.h"
#include "pod_tone_api.h"
#include "muse_settings.h"
#include "capabilities_registry.h"

#define RAM (MALLOC_CAP_8BIT|MALLOC_CAP_SPIRAM)
#define STAGED "/files/.pod-lua.tmp"
static const char *const paths[]={"/files/.pod1.lua","/files/.pod2.lua","/files/.pod3.lua"};
static portMUX_TYPE guard=portMUX_INITIALIZER_UNLOCKED;
static struct {
    unsigned epoch;
    bool running,changed;
    int slot,queued;
    struct {int event,x,y;} events[8];
    listing_t app;
    uint16_t *spare;
    pod_lua_view_t frame;
} screen={.slot=-1};
static atomic_int installing;
static atomic_uint owner;
static EXT_RAM_BSS_ATTR struct {
    unsigned owner,crc;
    int slot;
    size_t size,used;
    char data[APP_BYTES];
} transfer;

#include "pod_store_io.h"

static int load_app(const listing_t *app,pod_vm_t *vm,pod_lua_view_t *view)
{
    if(!muse_avatar_files_mount())return 500;
    int slot=usb_slot(app->info.id);
    if(slot>=0){
        char *buf=heap_caps_malloc(APP_BYTES,RAM);
        if(!buf)return 503;
        FILE *f=fopen(paths[slot],"rb");
        size_t n=f?fread(buf,1,APP_BYTES,f):0;
        if(f)fclose(f);
        int rc=n?vm_start(vm,buf,n,view):422;
        free(buf);
        return rc;
    }
    app_info_t *a=read_package(app);
    if(!a)return 422;
    int code=app_start(vm,a,view,false);
    free(a);
    return code;
}
static void runner(void *arg)
{
    (void)arg;
    for(;;){
        portENTER_CRITICAL(&guard);
        int slot=screen.slot;
        listing_t app=screen.app;
        unsigned epoch=screen.epoch;
        if(slot<0)screen.running=false;
        portEXIT_CRITICAL(&guard);
        if(slot<0)break;
        pod_vm_t vm={0};
        pod_lua_view_t v={0};
        int code=load_app(&app,&vm,&v);
        const capability_t *accel=NULL;
        if(code==200 && (!strcmp(app.info.id,"labirinto") || !strcmp(app.info.id,"gyro-maze") ||
           !strcmp(app.info.id,"vortex") || !strcmp(app.info.id,"drop-catch"))){
            accel=capabilities_registry_find("accel");
            if(accel && accel->start(accel,25)!=0)accel=NULL;
        }
        int64_t start=esp_timer_get_time();
        int event=0;
        int64_t checkpoint=start,next=start;
        unsigned active_owner=owner;
        unsigned ticks=0;
        for(;;){
            if(code!=200)v=(pod_lua_view_t){.title="App sospesa",.value="Errore",.note="Prova a reinstallare",.left="-",.right="-"};
            portENTER_CRITICAL(&guard);
            bool active=epoch==screen.epoch;
            if(active){
                int action=vm.draw.action;
                bool user=(action==1 && (event==1 || event==2)) || (action==2 && event==2) ||
                          (action==3 && event==1) || (action==6 && event==8);
                if(code==200 && (user || action==4 || action==5 || action==7)){
                    v.action=action;v.param=vm.draw.param;
                }else if(screen.changed){
                    v.action=screen.frame.action;v.param=screen.frame.param;
                }
                if(code==200 && vm.draw.frame && screen.spare){
                    uint16_t *tmp=screen.spare;screen.spare=vm.draw.frame;vm.draw.frame=tmp;
                    screen.changed=true;
                }
                if(memcmp(&screen.frame,&v,sizeof v))screen.changed=true;
                screen.frame=v;
            }
            portEXIT_CRITICAL(&guard);
            if(!active)break;
            if(code!=200){app_end(&vm);vTaskDelay(pdMS_TO_TICKS(100));continue;}
            ticks++;
            int64_t now=esp_timer_get_time();
            if(now-checkpoint>=30000000 && code==200 && owner==active_owner){
                game_save(&vm,app.info.id);
                checkpoint=now;
            }
            next+=vm.draw.frame?33333:40000;
            if(next<now)next=now;
            vTaskDelay(1+(TickType_t)((next-now)/(portTICK_PERIOD_MS*1000)));
            event=0;
            portENTER_CRITICAL(&guard);
            active=epoch==screen.epoch;
            if(active && screen.queued){
                event=screen.events[0].event;
                vm.draw.x=screen.events[0].x;vm.draw.y=screen.events[0].y;
                screen.queued--;
                memmove(screen.events,screen.events+1,screen.queued*sizeof(screen.events[0]));
            }
            portEXIT_CRITICAL(&guard);
            if(!active)break;
            if(accel){
                float a[3];
                if(accel->read(accel,a)==3){vm.draw.ax=-(int)(a[0]*100);vm.draw.ay=(int)(a[1]*100);}
            }
            code=vm_frame(&vm,event,(int)((esp_timer_get_time()-start)/1000),&v);
        }
        if(accel)accel->stop(accel);
        if(code==200 && owner==active_owner)game_save(&vm,app.info.id);
        app_end(&vm);
        ESP_LOGI("pod.lua","app=%s status=%d frames=%u peak=%u stack_free=%u",app.info.id,code,ticks,
                 (unsigned)vm.peak,(unsigned)uxTaskGetStackHighWaterMark(NULL));
    }
    vTaskDeleteWithCaps(NULL);
}

void pod_lua_close(void)
{
    portENTER_CRITICAL(&guard);
    screen.epoch++;screen.slot=-1;screen.queued=0;screen.changed=false;
    uint16_t *spare=screen.spare;screen.spare=NULL;
    portEXIT_CRITICAL(&guard);
    free(spare);
}
void pod_lua_open(const listing_t *app,uint16_t *spare)
{
    pod_lua_close();
    portENTER_CRITICAL(&guard);
    bool create=!screen.running;
    screen.running=true;screen.slot=0;screen.epoch++;screen.queued=0;
    screen.app=*app;screen.spare=spare;
    screen.frame=(pod_lua_view_t){0};screen.changed=false;
    portEXIT_CRITICAL(&guard);
    if(create && xTaskCreateWithCaps(runner,"lua_app",32768,NULL,1,NULL,RAM)!=pdPASS){
        portENTER_CRITICAL(&guard);
        screen.running=false;screen.changed=true;
        screen.frame=(pod_lua_view_t){.title="Memoria",.note="Riapri tra poco"};
        portEXIT_CRITICAL(&guard);
    }
}
void pod_lua_press(int event,int x,int y)
{
    portENTER_CRITICAL(&guard);
    if(event==5 && screen.queued && screen.events[screen.queued-1].event==5)screen.queued--;
    if(screen.queued<8){
        int i=screen.queued++;
        screen.events[i].event=event;screen.events[i].x=x;screen.events[i].y=y;
    }
    portEXIT_CRITICAL(&guard);
}
bool pod_lua_poll(pod_lua_view_t *view,uint16_t **front)
{
    portENTER_CRITICAL(&guard);
    bool ready=screen.changed;
    if(ready){
        *view=screen.frame;screen.changed=false;
        if(*front && screen.spare){
            uint16_t *tmp=*front;*front=screen.spare;screen.spare=tmp;
        }
    }
    portEXIT_CRITICAL(&guard);
    return ready;
}
void pod_lua_forget(void)
{
    owner++;
    pod_lua_close();
}

static int save_app(void)
{
    if(transfer.owner!=owner || !muse_avatar_files_mount())return 409;
    const char *path=paths[transfer.slot];
    if(!transfer.size)return unlink(path)==0 || errno==ENOENT?200:500;
    pod_vm_t vm;
    pod_lua_view_t v;
    int code=vm_start(&vm,transfer.data,transfer.size,&v);
    for(int i=0;i<3 && code==200;i++)code=vm_frame(&vm,i,(i+1)*100,&v);
    vm_stop(&vm);
    if(code!=200)return code;
    if(!muse_avatar_files_space(transfer.size+128*1024))return 507;
    FILE *file=fopen(STAGED,"wb");
    if(!file)return 500;
    bool ok=fwrite(transfer.data,1,transfer.size,file)==transfer.size;
    if(fclose(file) || !ok || owner!=transfer.owner || rename(STAGED,path)){
        unlink(STAGED);return 500;
    }
    return 200;
}

static void install_task(void *arg)
{
    (void)arg;
    int code=save_app();
    transfer.size=0;
    installing=code;
    vTaskDeleteWithCaps(NULL);
}

static int digit(char c)
{
    if(c>='0' && c<='9')return c-'0';
    if(c>='a' && c<='f')return c-'a'+10;
    return -1;
}

int pod_lua_usb(const char *cmd)
{
    portENTER_CRITICAL(&guard);
    bool in_use=screen.slot>=0 || screen.running;
    portEXIT_CRITICAL(&guard);
    if(in_use || installing==1 || !store_ready())return 409;
    if(!strncmp(cmd,"begin=",6)){
        unsigned slot,n,crc;
        char extra;
        transfer.size=0;
        if(sscanf(cmd+6,"%1u,%4u,%8x%c",&slot,&n,&crc,&extra)!=3 ||
           slot<1 || slot>3 || !n || n>APP_BYTES)return 400;
        transfer.slot=slot-1;transfer.owner=owner;transfer.size=n;transfer.crc=crc;transfer.used=0;
        return 200;
    }
    if(!strncmp(cmd,"part=",5)){
        unsigned at;
        const char *s=strchr(cmd+5,',');
        if(!s || !transfer.size || sscanf(cmd+5,"%4u",&at)!=1 || at!=transfer.used)return 400;
        size_t n=strlen(++s);
        if(n==0 || n%2 || n>256 || at+n/2>transfer.size)return 400;
        for(size_t i=0;i<n;i+=2){
            int a=digit(s[i]),b=digit(s[i+1]);
            if(a<0 || b<0 || !(a||b))return 400;
            transfer.data[at+i/2]=(char)(a*16+b);
        }
        transfer.used+=n/2;return 200;
    }
    if(!strcmp(cmd,"save")){
        if(!transfer.size || transfer.used!=transfer.size)return 400;
        uint32_t crc=0xffffffff;
        for(size_t i=0;i<transfer.used;i++){
            crc^=(unsigned char)transfer.data[i];
            for(int bit=0;bit<8;bit++)crc=(crc>>1)^(0xedb88320u&(0u-(crc&1)));
        }
        if(~crc!=transfer.crc)return 400;
    }else if(!strncmp(cmd,"reset=",6) && strlen(cmd)==7 && cmd[6]>='1' && cmd[6]<='3'){
        transfer.slot=cmd[6]-'1';transfer.size=0;transfer.owner=owner;
    }else return 400;
    installing=1;
    if(xTaskCreateWithCaps(install_task,"lua_install",32768,NULL,1,NULL,RAM)!=pdPASS){
        installing=0;return 503;
    }
    for(int i=0;i<500 && installing==1;i++)vTaskDelay(pdMS_TO_TICKS(10));
    return installing==1?504:installing;
}
