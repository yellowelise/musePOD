#pragma once
#include <math.h>
#include "pod_store.h"
#ifdef ESP_PLATFORM
#include "esp_random.h"
#endif
typedef struct {
    uint16_t *frame,*art;
    int budget,x,y,ax,ay,volume,tone,action,param;
    unsigned random,art_count;
    bool clock,voice,volume_app,dirty;
    int32_t saved[16];
} game_draw_t;
static game_draw_t *draw_context(lua_State *L)
{
    return *(game_draw_t **)lua_getextraspace(L);
}
static int coord(lua_State *L,int i)
{
    lua_Number n=lua_tonumber(L,i);
    return n>=-512 && n<=512?(int)n:0;
}
static uint16_t ink(lua_State *L,int i)
{
    unsigned v=(unsigned)lua_tointeger(L,i);
    return (uint16_t)(((v>>8)&0xf800)|((v>>5)&0x7e0)|((v>>3)&31));
}
static void plot(game_draw_t *g,int x,int y,uint16_t c)
{
    if((unsigned)x<234 && (unsigned)y<234)g->frame[y*234+x]=c;
}
static void draw_cost(lua_State *L,int n)
{
    game_draw_t *g=draw_context(L);
    if(!g->frame || (g->budget-=n)<0)luaL_error(L,"drawing limit");
}
static int draw_rect(lua_State *L)
{
    game_draw_t *g=draw_context(L);
    int x=coord(L,1),y=coord(L,2),w=coord(L,3),h=coord(L,4);
    if(w<=0 || h<=0)return 0;
    draw_cost(L,w*h+20);
    uint16_t c=ink(L,5);
    for(int v=0;v<h;v++)for(int u=0;u<w;u++)plot(g,u+x,v+y,c);
    return 0;
}
static void disk(game_draw_t *g,int x,int y,int r,uint16_t c)
{
    for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r)plot(g,x+i,y+j,c);
}
static int draw_disk(lua_State *L)
{
    int r=coord(L,3);
    draw_cost(L,4*r*r+20);
    disk(draw_context(L),coord(L,1),coord(L,2),r,ink(L,4));
    return 0;
}
static int draw_line(lua_State *L)
{
    int x=coord(L,1),y=coord(L,2),dx=coord(L,3)-x,dy=coord(L,4)-y,r=coord(L,5)/2;
    int n=abs(dx)>abs(dy)?abs(dx):abs(dy);
    if(!n)n=1;
    draw_cost(L,(n+1)*(2*r+1)*(2*r+1)+20);
    uint16_t c=ink(L,6);
    for(int i=0;i<=n;i++)disk(draw_context(L),x+dx*i/n,y+dy*i/n,r,c);
    return 0;
}
static int draw_digit(lua_State *L)
{
    static const char *digits[]={"75557","26227","71747","71717","55711","74717","74757","71111","75757","75717"};
    int x=coord(L,1),y=coord(L,2),n=coord(L,3);
    if(n<0 || n>=10)return 0;
    draw_cost(L,200);
    uint16_t c=ink(L,4);
    for(int j=0;j<15;j++)for(int i=0;i<9;i++)
        if((digits[n][j/3]-'0')&(4>>(i/3)))plot(draw_context(L),x+i-4,y+j-7,c);
    return 0;
}
static int draw_actor(lua_State *L)
{
    game_draw_t *g=draw_context(L);
    if(g->art_count!=ART_PX)return 0;
    draw_cost(L,1760);
    int x=coord(L,1)-22,y=coord(L,2)-20;
    uint16_t *p=g->art+ICON_PX+GAME_PX+1760*(coord(L,3)&1);
    for(int j=0;j<40;j++)for(int i=0;i<44;i++)if(p[j*44+i])plot(g,x+i,y+j,p[j*44+i]);
    return 0;
}
static int math_call(lua_State *L)
{
    game_draw_t *g=draw_context(L);
    float x=lua_tonumber(L,1);
    switch(lua_tointeger(L,lua_upvalueindex(1))){
    case 0:lua_pushnumber(L,sinf(x*0.017453293f));break;
    case 1:lua_pushnumber(L,cosf(x*0.017453293f));break;
    case 2:lua_pushnumber(L,sqrtf(x));break;
    case 3:lua_pushnumber(L,fmodf(360+atan2f(x,-lua_tonumber(L,2))*57.29578f,360));break;
    default:{
        int n=coord(L,1);
        g->random=1664525*g->random+1013904223;
        lua_pushinteger(L,n>0?(g->random>>8)%(unsigned)n:0);
    }}
    return 1;
}
enum { SET_LEVEL=1,SET_TONE,PREVIEW,CHIRP,AWAKE,CHANNEL_TOGGLE };
static int device_call(lua_State *L)
{
    game_draw_t *g=draw_context(L);
    int cmd=lua_tointeger(L,lua_upvalueindex(1)),v=coord(L,1);
    if(cmd==SET_LEVEL){
        if(lua_gettop(L) && g->volume_app){g->volume=v<0?0:v>100?100:v;g->action=cmd;g->param=g->volume;}
        lua_pushinteger(L,g->volume);
    }else if(cmd==SET_TONE){
        if(lua_gettop(L) && g->voice && v>=0 && v<5){g->tone=v;g->action=cmd;g->param=v;}
        lua_pushinteger(L,g->tone);
    }else if(cmd==CHANNEL_TOGGLE){
        if(g->voice)g->action=cmd;
        lua_pushliteral(L,"Canale voce");
    }else{
        if((cmd==PREVIEW && g->voice && v>=0 && v<5) || (g->clock && (cmd==CHIRP || cmd==AWAKE))){
            g->action=cmd;g->param=v;
        }
        lua_pushboolean(L,g->action==cmd);
    }
    return 1;
}
#include "pod_engine.h"
static void register_draw(lua_State *L,game_draw_t *g)
{
    *(game_draw_t **)lua_getextraspace(L)=g;
    if(g->art_count==ART2_PX)engine_register(L);
    lua_register(L,"box",draw_rect);lua_register(L,"dot",draw_disk);lua_register(L,"line",draw_line);
    lua_register(L,"actor",draw_actor);lua_register(L,"num",draw_digit);
    const char *names[]={"sin","cos","sqrt","angle","rand","volume","tone","preview","chirp","awake","channel"};
    for(int i=0;i<11;i++){
        lua_pushinteger(L,i<5?i:i-4);
        lua_pushcclosure(L,i<5?math_call:device_call,1);
        lua_setglobal(L,names[i]);
    }
}
