/* Six landscape games. Positions are in logical pixels (2 panel pixels each).
 * Advance time explicitly so the same rules run in the emulator and host tests. */
#pragma once
#include "pod_round.h"

typedef struct {
    enum deck_page kind;
    uint32_t seed, age;
    int score, goal, lives, effect, pause, fx, fy;
    bool started, over, won, hit;
    float x,y,vy,obstacle;
    int lane, gap, direction, width, left[11], span[11];
    int target, insects[4][2];
} adventure_t;

static void adv_spawn(adventure_t *a)
{
    switch (a->kind) {
    case POD_FOX:
        a->obstacle=220+pod_random(&a->seed,40);
        break;
    case POD_REEF:
        a->obstacle=224;
        a->gap=100+pod_random(&a->seed,29);
        break;
    case POD_SPACE:
        a->direction=pod_random(&a->seed,360);
        a->obstacle=83;
        break;
    case POD_FROG:
        a->target=pod_random(&a->seed,4);
        for (int i=0;i<4;i++) {
            a->insects[i][0]=48+44*i+pod_random(&a->seed,9);
            a->insects[i][1]=62+pod_random(&a->seed,60);
        }
        a->obstacle=2250-90*a->score;
        break;
    case POD_SKI:
        a->gap=pod_random(&a->seed,3);
        a->obstacle=104;
        break;
    case POD_TOWER:
        a->direction=(a->score%2)?-1:1;
        a->x=a->direction>0?17:217-a->width;
        break;
    default: break;
    }
}

static void adv_init(adventure_t *a, enum deck_page kind, uint32_t seed)
{
    *a=(adventure_t){.kind=kind,.seed=seed,.lives=3,.goal=10,.lane=1};
    switch(kind) {
    case POD_FOX: a->x=67; a->y=150; break;
    case POD_REEF: a->x=65; a->y=112; a->goal=7; break;
    case POD_SPACE: a->x=117; a->y=118; a->goal=12; break;
    case POD_FROG: a->x=117; a->y=154; a->goal=12; break;
    case POD_SKI: a->x=117; a->y=155; break;
    case POD_TOWER: a->width=a->span[0]=76; a->left[0]=79; break;
    default: break;
    }
    adv_spawn(a);
    if (kind==POD_FOX) a->obstacle=174;
    if (kind==POD_REEF) a->obstacle=169;
    if (kind==POD_SKI) a->obstacle=118;
    if (kind==POD_TOWER) a->x=52;
}

static void adv_impact(adventure_t *a, int x, int y, bool hit)
{
    a->effect=320; a->fx=x; a->fy=y; a->hit=hit;
    if (hit) a->won=++a->score==a->goal;
    else --a->lives;
    a->over=a->won || !a->lives;
    if (a->over) return;
    if (!hit) {
        a->pause=550;
        if (a->kind==POD_REEF) { a->y=112; a->vy=0; }
    }
    adv_spawn(a);
}

static void adv_rock(const adventure_t *a, int *x, int *y)
{
    float angle=a->direction*.017453293f;
    *x=117+(int)lroundf(a->obstacle*cosf(angle));
    *y=118+(int)lroundf(.76f*a->obstacle*sinf(angle));
}

static int adv_insect_y(const adventure_t *a, int i)
{
    return a->insects[i][1]+(int)(4*sinf(a->age*.005f+i));
}

static void adv_tap(adventure_t *a,int x,int y)
{
    if (a->over || a->pause>0) return;
    a->started=true;
    switch(a->kind) {
    case POD_FOX:
        if (a->y>=150) a->vy=-207;
        break;
    case POD_REEF:
        a->vy=-86;
        break;
    case POD_SPACE: {
        if (a->effect>145) break;
        int rx,ry;
        adv_rock(a,&rx,&ry);
        float dx=x-117,dy=y-118,ax=rx-117,ay=ry-118;
        float range=hypotf(dx,dy);
        if (range<10) break;
        if (dx*ax+dy*ay>0 && fabsf(dx*ay-dy*ax)<16*range) adv_impact(a,rx,ry,true);
        else { a->effect=160; a->fx=x; a->fy=y; a->hit=false; }
        break;
    }
    case POD_FROG:
        if (a->effect>155) break;
        for (int i=0;i<4;i++) {
            int dx=x-a->insects[i][0],dy=y-adv_insect_y(a,i);
            if (dx*dx+dy*dy<=20*20) {
                adv_impact(a,x,y,i==a->target);
                break;
            }
        }
        break;
    case POD_SKI:
        a->lane=x<94?0:x>140?2:1;
        break;
    case POD_TOWER: {
        int base=a->left[a->score], end=base+a->width, x0=(int)a->x;
        int l=x0>base?x0:base;
        int right=x0+a->width<end?x0+a->width:end;
        bool good=right-l>=7 || abs(x0-base)<=4;
        if (good) {
            if (abs(x0-base)<=4) { l=base; right=end; }
            a->left[a->score+1]=l;
            a->width=a->span[a->score+1]=right-l;
        }
        adv_impact(a,l,160-10*a->score,good);
        break;
    }
    default: break;
    }
}

static void adv_step(adventure_t *a,float dt)
{
    switch(a->kind) {
    case POD_FOX:
        a->vy+=515*dt;
        a->y+=a->vy*dt;
        if (a->y>=150) { a->y=150; a->vy=0; }
        a->obstacle-=dt*(88+5*a->score);
        if (fabsf(a->obstacle-a->x)<18 && a->y>131) adv_impact(a,a->x,a->y,false);
        else if (a->obstacle<a->x-20) adv_impact(a,a->x,a->y,true);
        break;
    case POD_REEF: {
        a->vy+=214*dt;
        a->y+=a->vy*dt;
        if (a->y<54) { a->y=54; a->vy=0; }
        if (a->y>174) { a->y=174; a->vy=0; }
        a->obstacle-=dt*(48+4*a->score);
        if (fabsf(a->obstacle-a->x)<22 && fabsf(a->y-a->gap)>27) adv_impact(a,a->x,a->y,false);
        else if (a->obstacle<a->x-23) adv_impact(a,a->x,a->y,true);
        break;
    }
    case POD_SPACE: {
        a->obstacle-=dt*(26+2*a->score);
        if (a->obstacle<23) adv_impact(a,117,118,false);
        break;
    }
    case POD_FROG:
        a->obstacle-=1000*dt;
        if (a->obstacle<=0) adv_impact(a,a->insects[a->target][0],adv_insect_y(a,a->target),false);
        break;
    case POD_SKI: {
        float dest=117+48*(a->lane-1);
        a->x+=fminf(305*dt,fmaxf(-305*dt,dest-a->x));
        a->obstacle+=dt*(32+2*a->score);
        if (a->obstacle>=155) adv_impact(a,a->x,155,fabsf(a->x-(117+48*(a->gap-1)))<24);
        break;
    }
    case POD_TOWER:
        a->x+=a->direction*(66+6*a->score)*dt;
        if (a->x<17) { a->direction=1; a->x=17; }
        if (a->x>217-a->width) { a->direction=-1; a->x=217-a->width; }
        break;
    default: break;
    }
}

static bool adv_update(adventure_t *a,uint32_t ms)
{
    if (!ms || (a->over && !a->effect)) return false;
    if (ms>100) ms=100;
    a->age+=ms;
    a->effect=a->effect>(int)ms?a->effect-(int)ms:0;
    if (a->pause>0) { a->pause-=(int)ms; return true; }
    if (!a->started && a->kind!=POD_TOWER) return true;
    while (ms && !a->over && a->pause<=0) {
        unsigned step=ms>10?10:ms;
        adv_step(a,.001f*step);
        ms-=step;
    }
    return true;
}
