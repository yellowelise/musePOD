/* Games played on a disc. Angles start at twelve and increase clockwise.
 * Game state is independent of LVGL. Time is supplied by the caller. */
#pragma once
#include "pod_games.h"
#include <math.h>

enum deck_page { DECK_CLOSED, DECK_MENU, TRIS, ECHO, MAZE, PAIRS, LIGHTS, REACT,
                 TOOLS, COUNTDOWN, WATCH, VOLUME, CHANNEL,
                 POD_ORBIT, POD_SHIELD, POD_BOUNCE, POD_LANES, POD_PINS,
                 POD_RINGS, POD_KNOTS, POD_RECALL, POD_PEGS, POD_SONAR,
                 POD_FOX, POD_REEF, POD_SPACE, POD_FROG, POD_SKI, POD_TOWER };

typedef struct {
    enum deck_page kind;
    uint32_t seed;
    int score, goal, lives, moves;
    bool started, over, won;
    int flash;                 /* signed milliseconds of success or miss feedback */
    int selection;
    int slot[10];
    float angle, target, distance, paddle;
    float x,y,vx,vy;
    int lane;
    int history[10];
    int probe_x[8],probe_y[8];
} round_game_t;

static float round_wrap(float a)
{
    while (a>=360) a-=360;
    while (a<0) a+=360;
    return a;
}

static float round_gap(float a, float b)
{
    float d=fabsf(round_wrap(a)-round_wrap(b));
    return d>180 ? 360-d : d;
}

static float round_angle(float x, float y)
{
    return round_wrap(atan2f(x,-y)*57.29578f);
}

static int round_index(float angle, int count)
{
    return ((int)(angle*count/360.0f+0.5f))%count;
}

static bool knots_clear(const round_game_t *r)
{
    for (int i=0;i<8;i++) {
        int diff=abs(r->slot[i]-r->slot[(i+1)%8]);
        if (diff!=1 && diff!=7) return false;
    }
    return true;
}

/* Return the new bit mask or zero for an illegal jump. The board wraps at 12. */
static int peg_jump(int mask, int from, int to)
{
    int diff=(to-from+10)%10;
    if (diff!=2 && diff!=8) return 0;
    int mid=(from+(diff==2?1:9))%10;
    int pair=(1<<from)|(1<<mid);
    if ((mask&pair)!=pair || (mask&(1<<to))) return 0;
    return (mask^pair)|(1<<to);
}

static bool pegs_stuck(int mask)
{
    for (int i=0;i<10;i++)
        if (peg_jump(mask,i,(i+2)%10) || peg_jump(mask,i,(i+8)%10)) return false;
    return true;
}

static int pegs_make(round_game_t *r)
{
    /* Work backwards from a single marble. Every generated board has a solution. */
    int mask=1<<pod_random(&r->seed,10);
    for (int step=0;step<6;step++) {
        int next=0;
        unsigned choices=0;
        for (int i=0;i<10;i++) for (int d=1;d<=9;d+=8) {
            int m=peg_jump(1023^mask,i,(i+2*d)%10);
            if (m && !pod_random(&r->seed,++choices)) next=m^1023;
        }
        if (!choices) break;
        mask=next;
        r->goal++;
    }
    return mask;
}

static void round_init(round_game_t *r, enum deck_page kind, uint32_t seed)
{
    *r=(round_game_t){.seed=seed,.kind=kind,.selection=-1,.lives=3,.goal=8};
    switch (kind) {
    case POD_ORBIT:
        r->target=85+pod_random(&r->seed,190);
        r->started=true;
        break;
    case POD_SHIELD:
        r->target=90+pod_random(&r->seed,180);
        r->distance=120;
        r->goal=10;
        break;
    case POD_BOUNCE:
        r->vx=40; r->vy=-85;
        r->goal=10;
        break;
    case POD_LANES:
        r->target=180;
        r->lane=1;
        r->goal=12;
        break;
    case POD_PINS:
        r->slot[0]=0; r->slot[1]=180;
        r->angle=90;
        r->started=true;
        break;
    case POD_RINGS:
        for (int i=0;i<3;i++) r->slot[i]=1+pod_random(&r->seed,7);
        break;
    case POD_KNOTS:
    case POD_RECALL:
        do {
            for (int i=0;i<8;i++) {
                int j=pod_random(&r->seed,i+1);
                r->slot[i]=r->slot[j];
                r->slot[j]=i;
            }
        } while (knots_clear(r));
        break;
    case POD_PEGS:
        r->goal=0;
        r->history[0]=pegs_make(r);
        break;
    case POD_SONAR:
        do {
            r->x=(int)pod_random(&r->seed,207)-103;
            r->y=(int)pod_random(&r->seed,207)-103;
        } while (r->x*r->x+r->y*r->y>103*103);
        break;
    default: break;
    }
}

static void round_point(round_game_t *r, bool hit)
{
    if (hit) {
        r->flash=200;
        if (++r->score==r->goal) r->over=r->won=true;
    } else {
        r->flash=-260;
        if (!--r->lives) r->over=true;
    }
}

static void round_steer(round_game_t *r, int x, int y)
{
    if (r->over || x*x+y*y<24*24) return;
    if (r->kind==POD_SHIELD || r->kind==POD_BOUNCE) {
        r->paddle=round_angle(x,y);
        r->started=true;
    }
}

static void round_tap(round_game_t *r, int x, int y)
{
    if (r->over || x*x+y*y>134*134) return;
    float radius=sqrtf(x*x+y*y);
    float a=round_angle(x,y);
    int i=round_index(a,8);
    switch (r->kind) {
    case POD_ORBIT:
        if (r->flash) return;
        round_point(r,round_gap(r->angle,r->target)<=32-2*r->score);
        r->target=round_wrap(r->angle+90+pod_random(&r->seed,180));
        break;
    case POD_SHIELD:
    case POD_BOUNCE:
        round_steer(r,x,y);
        break;
    case POD_LANES:
        if (r->started) r->lane^=1;
        r->started=true;
        break;
    case POD_PINS: {
        if (r->flash) return;
        int pin=(int)round_wrap(180-r->angle);
        for (int j=0;j<r->score+2;j++) {
            if (round_gap(pin,r->slot[j])<18) { round_point(r,false); return; }
        }
        r->slot[r->score+2]=pin;
        round_point(r,true);
        break;
    }
    case POD_RINGS: {
        if (radius<22) return;
        int ring=radius<59 ? 0 : radius<96 ? 1 : 2;
        r->slot[ring]=(r->slot[ring]+1)%8;
        if (ring>0) r->slot[ring-1]=(r->slot[ring-1]+1)%8;
        ++r->moves;
        if (!(r->slot[0]|r->slot[1]|r->slot[2])) r->over=r->won=true;
        break;
    }
    case POD_KNOTS:
        if (radius<72) return;
        if (r->selection<0) r->selection=i;
        else {
            int j=r->selection;
            r->selection=-1;
            if (i==j) return;
            int temp=r->slot[i]; r->slot[i]=r->slot[j]; r->slot[j]=temp;
            ++r->moves;
            if (knots_clear(r)) r->over=r->won=true;
        }
        break;
    case POD_RECALL:
        if (radius<68 || r->slot[i]<r->score) return;
        if (r->slot[i]==r->score) round_point(r,true);
        else { r->selection=i; round_point(r,false); }
        break;
    case POD_PEGS: {
        if (radius<36) {
            if (r->score) --r->score;
            r->selection=-1;
            return;
        }
        if (radius<73) return;
        i=round_index(a,10);
        int mask=r->history[r->score];
        if (mask&(1<<i)) r->selection=r->selection==i ? -1 : i;
        else if (r->selection>=0) {
            int next=peg_jump(mask,r->selection,i);
            if (!next) { r->flash=-250; return; }
            r->selection=-1;
            r->history[++r->score]=next;
            if (r->score==r->goal) r->over=r->won=true;
        }
        break;
    }
    case POD_SONAR:
        r->distance=hypotf(x-r->x,y-r->y);
        r->probe_x[r->moves]=x;
        r->probe_y[r->moves]=y;
        ++r->moves;
        r->won=r->distance<=17;
        r->over=r->won || r->moves==8;
        break;
    default: break;
    }
}

static void bounce_step(round_game_t *r, float dt)
{
    r->x+=r->vx*dt; r->y+=r->vy*dt;
    float length=hypotf(r->x,r->y);
    if (length<106) return;
    float impact=round_angle(r->x,r->y);
    bool hit=round_gap(impact,r->paddle)<=35;
    round_point(r,hit);
    if (!hit) {
        r->x=r->y=0;
        r->vx=40; r->vy=-85;
        r->started=false;
        return;
    }
    /* Reflect around the contact normal. Hitting off-centre adds spin. */
    float nx=r->x/length, ny=r->y/length;
    float dot=r->vx*nx+r->vy*ny;
    float spin=(round_wrap(impact-r->paddle+180)-180)*1.5f;
    float vx=r->vx-2*dot*nx-spin*ny, vy=r->vy-2*dot*ny+spin*nx;
    float gain=(100+9*r->score)/hypotf(vx,vy);
    r->vx=vx*gain; r->vy=vy*gain;
    r->x=nx*105; r->y=ny*105;
}

/* Cap time lost to host sleep and subdivide motion to avoid tunnelling. */
static bool round_tick(round_game_t *r, uint32_t ms)
{
    if (r->over || !ms) return false;
    if (ms>100) ms=100;
    bool redraw=r->flash!=0;
    if (r->flash) {
        if (abs(r->flash)<=(int)ms) r->flash=0;
        else r->flash+=r->flash<0 ? (int)ms : -(int)ms;
    }
    if (!r->started) return redraw;
    float dt=ms*0.001f;
    switch (r->kind) {
    case POD_ORBIT:
        r->angle=round_wrap(r->angle+dt*(98+10*r->score)*(r->score%2?-1:1));
        break;
    case POD_SHIELD:
        r->distance-=dt*(36+4*r->score);
        if (r->distance<=62) {
            round_point(r,round_gap(r->target,r->paddle)<=38);
            r->target=round_wrap(r->target+65+pod_random(&r->seed,230));
            r->distance=120;
        }
        break;
    case POD_BOUNCE:
        while (ms && r->started && !r->over) {
            uint32_t step=ms<10?ms:10;
            bounce_step(r,step*.001f);
            ms-=step;
        }
        break;
    case POD_LANES: {
        float step=dt*(88+7*r->score);
        float remaining=round_wrap(r->target-r->angle);
        r->angle=round_wrap(r->angle+step);
        if (remaining<=step) {
            round_point(r,r->slot[0]==r->lane);
            r->target=round_wrap(r->angle+130+pod_random(&r->seed,100));
            r->slot[0]=pod_random(&r->seed,2);
        }
        break;
    }
    case POD_PINS:
        r->angle=round_wrap(r->angle+dt*(52+6*r->score));
        break;
    default: return redraw;
    }
    return true;
}
