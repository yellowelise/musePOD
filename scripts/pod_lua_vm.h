/* No standard libraries, loaders or native callbacks in the script environment. */
#pragma once
#include <stdlib.h>
#include <string.h>
#include "pod_lua.h"
#include "pod_lua/lua.h"
#include "pod_lua/lauxlib.h"
#include "pod_canvas.h"
#define APP_BYTES 4096
#define HEAP_LIMIT (256*1024)
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#define VM_REALLOC(p,n) heap_caps_realloc(p,n,MALLOC_CAP_8BIT|MALLOC_CAP_SPIRAM)
#else
#define VM_REALLOC(p,n) realloc(p,n)
#endif

typedef struct {
    lua_State *state;
    size_t used, peak;
    int event, ms;
    game_draw_t draw;
    pod_lua_view_t *output;
} pod_vm_t;

static void *vm_alloc(void *ud,void *block,size_t old,size_t size)
{
    pod_vm_t *vm=ud;
    if(!block)old=0;
    if(!size){free(block);vm->used-=old;return NULL;}
    if(size>HEAP_LIMIT-(vm->used-old))return NULL;
    void *next=VM_REALLOC(block,size);
    if(next){
        vm->used=vm->used-old+size;
        if(vm->used>vm->peak)vm->peak=vm->used;
    }
    return next;
}
static void vm_limit(lua_State *L,lua_Debug *debug)
{
    (void)debug;
    luaL_error(L,"instruction limit");
}
static int vm_run(lua_State *L)
{
    pod_vm_t *vm=lua_touserdata(L,1);
    lua_pushvalue(L,2);
    lua_pushinteger(L,vm->event);
    lua_pushinteger(L,vm->ms);
    lua_pushinteger(L,vm->draw.x);
    lua_pushinteger(L,vm->draw.y);
    lua_pushinteger(L,vm->draw.ax);
    lua_pushinteger(L,vm->draw.ay);
    lua_call(L,6,6);
    pod_lua_view_t *v=vm->output;
    char *fields[]={v->title,v->value,v->note,v->left,v->right};
    const size_t caps[]={sizeof v->title,sizeof v->value,sizeof v->note,sizeof v->left,sizeof v->right};
    for(int i=0;i<5;i++){
        size_t n;
        const char *s=lua_tolstring(L,3+i,&n);
        if(!s || n>=caps[i] || memchr(s,0,n))return luaL_error(L,"invalid label");
        for(size_t j=0;j<n;j++)
            if((unsigned char)s[j]<32 || (unsigned char)s[j]>126)return luaL_error(L,"ASCII required");
        memcpy(fields[i],s,n+1);
    }
    lua_Integer p=lua_tointeger(L,8);
    v->progress=p<0?0:p>100?100:(int)p;
    return 0;
}
static int vm_frame(pod_vm_t *vm,int event,int ms,pod_lua_view_t *out)
{
    lua_State *L=vm->state;
    vm->event=event;vm->ms=ms;vm->output=out;
    *out=(pod_lua_view_t){0};
    vm->draw.budget=vm->draw.art_count==ART2_PX?400000:110000;
    vm->draw.action=0;
    if(vm->draw.frame){
        if(vm->draw.art_count==ART_PX || vm->draw.art_count==ART2_PX)memcpy(vm->draw.frame,vm->draw.art+ICON_PX,GAME_PX*2);
        else memset(vm->draw.frame,0,GAME_PX*2);
    }
    lua_sethook(L,vm_limit,LUA_MASKCOUNT,vm->draw.frame?48000:8000);
    lua_pushcfunction(L,vm_run);
    lua_pushlightuserdata(L,vm);
    lua_pushvalue(L,1);
    return lua_pcall(L,2,0,0)==LUA_OK?200:422;
}
static int vm_open(pod_vm_t *vm,const char *src,size_t len,pod_lua_view_t *out,game_draw_t draw)
{
    *vm=(pod_vm_t){.draw=draw};
    lua_State *L=vm->state=lua_newstate(vm_alloc,vm);
    if(!L)return 503;
    if(draw.art_count)register_draw(L,&vm->draw);
    lua_sethook(L,vm_limit,LUA_MASKCOUNT,draw.frame?120000:8000);
    if(luaL_loadbufferx(L,src,len,"pod","t")!=LUA_OK)return 400;
    if(lua_pcall(L,0,1,0)!=LUA_OK || !lua_isfunction(L,1))return 422;
    return vm_frame(vm,3,0,out);
}
static int vm_start(pod_vm_t *vm,const char *src,size_t len,pod_lua_view_t *out)
{
    return vm_open(vm,src,len,out,(game_draw_t){0});
}
static void vm_stop(pod_vm_t *vm)
{
    if(vm->state)lua_close(vm->state);
    vm->state=NULL;
}
