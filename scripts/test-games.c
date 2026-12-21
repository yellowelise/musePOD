#include <assert.h>
#include <stdio.h>
#include "pod_sprites.h"

static void test_adventures(void)
{
    static landscape_t layers;
    for (int group=0;group<4;group++) px_menu(&layers,group,group<2?6:5,63);
    for (int kind=POD_FOX;kind<=POD_TOWER;kind++) {
        px_landscape(layers.sky,kind);
        for (unsigned seed=1;seed<=64;seed++) for(int win=0;win<=1;win++) {
            adventure_t a;
            adv_init(&a,kind,seed);
            assert(a.lives==3 && !a.over);
            adv_update(&a,100);
            assert(!a.started && !a.score);
            if (kind!=POD_TOWER) adv_tap(&a,117,166);
            for (int frame=0;frame<3000 && !a.over;frame++) {
                if (win) {
                    switch(kind) {
                    case POD_FOX:
                        if(a.obstacle<108 && a.obstacle>100) adv_tap(&a,117,120);
                        break;
                    case POD_REEF:
                        if(a.y>=a.gap+6 && a.vy>0) adv_tap(&a,117,120);
                        break;
                    case POD_SPACE: {
                        int x,y;
                        adv_rock(&a,&x,&y);
                        if (frame%12==0) adv_tap(&a,x,y);
                        break;
                    }
                    case POD_FROG:
                        if(frame%12==0) adv_tap(&a,a.insects[a.target][0],adv_insect_y(&a,a.target));
                        break;
                    case POD_SKI:
                        adv_tap(&a,69+a.gap*48,135);
                        break;
                    case POD_TOWER:
                        if (fabsf(a.x-a.left[a.score])<=3) adv_tap(&a,117,121);
                        break;
                    }
                } else {
                    if(kind==POD_SKI) adv_tap(&a,a.gap==0?165:69,135);
                    if(kind==POD_TOWER && (a.score==0 || fabsf(a.x-a.left[a.score])>60)) adv_tap(&a,117,125);
                }
                adv_update(&a,40);
                if(seed==1 && frame%5==0) px_motion(&layers,&a);
            }
            if (!a.over || a.won!=win) fprintf(stderr,"adventure %d seed %u win %d score %d lives %d\n",kind,seed,win,a.score,a.lives);
            assert(a.over && a.won==win);
            assert(win ? (a.score==a.goal && a.lives==3) : a.lives==0);
            px_motion(&layers,&a);
            int score=a.score;
            adv_tap(&a,117,117);
            assert(a.score==score);
        }
    }
    puts("384 adventure wins, 384 losses, character animation and pixel rendering OK");
}

static void touch_slot(round_game_t *r, int i, int n)
{
    float angle=i*6.2831853f/n;
    round_tap(r,lroundf(104*sinf(angle)),lroundf(-104*cosf(angle)));
}

static bool clear_pegs(round_game_t *r)
{
    if (r->won) return true;
    int mask=r->history[r->score];
    if (pegs_stuck(mask)) return false;
    for (int i=0;i<10;i++) for (int j=0;j<10;j++) {
        int next=peg_jump(mask,i,j);
        if (!next) continue;
        touch_slot(r,i,10);
        touch_slot(r,j,10);
        assert(r->history[r->score]==next);
        if (clear_pegs(r)) return true;
        round_tap(r,0,0);
        assert(r->history[r->score]==mask);
    }
    return false;
}

static void test_puzzles(unsigned seed)
{
    round_game_t r;
    round_init(&r,POD_RINGS,seed);
    for (int i=2;i>=0;i--)
        for (int k=0;k<8 && r.slot[i];k++) round_tap(&r,40+37*i,0);
    assert(r.over && r.won && r.moves>0);

    round_init(&r,POD_KNOTS,seed);
    assert(!knots_clear(&r));
    for (int i=0;i<8 && !r.over;i++) {
        int j=0;
        while(j<8 && r.slot[j]!=i) j++;
        assert(j<8);
        if (i==j) continue;
        touch_slot(&r,i,8);
        touch_slot(&r,j,8);
    }
    assert(r.won && knots_clear(&r));

    round_init(&r,POD_RECALL,seed);
    for (int n=0;n<8;n++) {
        int i=0;
        while (i<8 && r.slot[i]!=n) i++;
        assert(i<8);
        touch_slot(&r,i,8);
        assert(r.score==n+1);
    }
    assert(r.won && r.lives==3);
    round_init(&r,POD_RECALL,seed);
    for(int i=0;i<3;i++) touch_slot(&r,r.slot[0]?0:1,8);
    assert(r.over && !r.won);

    round_init(&r,POD_PEGS,seed);
    assert(r.goal>=3 && r.goal<=6);
    assert(clear_pegs(&r));
    int last=r.history[r.score];
    assert(last && !(last&(last-1)));

    round_init(&r,POD_SONAR,seed);
    round_tap(&r,0,0);
    assert(fabsf(r.distance-hypotf(r.x,r.y))<0.01f);
    round_tap(&r,r.x,r.y);
    assert(r.won);
    round_init(&r,POD_SONAR,seed);
    for (int i=0;i<12;i++) round_tap(&r,125,0);
    assert(r.over && !r.won && r.moves==8);
}

static void test_action(enum deck_page kind,unsigned seed)
{
    round_game_t r;
    round_init(&r,kind,seed);
    for (int frame=0;frame<3000 && !r.over;frame++) {
        if (kind==POD_ORBIT && round_gap(r.angle,r.target)<5) round_tap(&r,0,0);
        if (kind==POD_SHIELD) {
            float a=r.target*.017453293f;
            round_steer(&r,200*sinf(a),-200*cosf(a));
        }
        if (kind==POD_BOUNCE) {
            round_steer(&r,r.x+r.vx*.6f,r.y+r.vy*.6f);
            assert(isfinite(r.vx) && isfinite(r.vy));
            assert(hypotf(r.x,r.y)<107);
        }
        if (kind==POD_LANES && (!r.started || r.lane!=r.slot[0])) round_tap(&r,0,0);
        if (kind==POD_PINS) {
            bool clear=true;
            for (int i=0;i<r.score+2;i++) if (round_gap(180-r.angle,r.slot[i])<21) clear=false;
            if (clear) round_tap(&r,0,0);
        }
        round_tick(&r,40);
    }
    assert(r.over && r.won && r.score==r.goal && r.lives==3);
    round_init(&r,kind,seed);
    for (int frame=0;frame<3000 && !r.over;frame++) {
        if (kind==POD_ORBIT && round_gap(r.angle,r.target)>70) round_tap(&r,0,0);
        if (kind==POD_SHIELD || kind==POD_BOUNCE) {
            round_steer(&r,0,110);
            if (kind==POD_SHIELD) r.paddle=round_wrap(r.target+180);
        }
        if (kind==POD_LANES && (!r.started || r.lane==r.slot[0])) round_tap(&r,0,0);
        if (kind==POD_PINS && round_gap(r.angle,180)<10) round_tap(&r,0,0);
        round_tick(&r,40);
    }
    assert(r.over && !r.won && r.lives==0);
}

static void test_maze(unsigned seed)
{
    pod_game_t g = {.seed=seed};
    maze_make(&g);
    int queue[81]={10}, parent[81]={0}, head=0, tail=1;
    parent[10]=-1;
    const int dirs[]={1,-1,9,-9};
    while(head<tail){
        int i=queue[head++];
        for(int d=0;d<4;d++){
            int next=i+dirs[d];
            if(!g.cells[next] || parent[next]) continue;
            parent[next]=i;
            queue[tail++]=next;
        }
    }
    assert(tail==31 && parent[POD_EXIT]);
    int path[81],n=0;
    for(int p=POD_EXIT;p!=10;p=parent[p])path[n++]=p;
    assert(!maze_move(&g,.10f,.12f) && !maze_move(&g,-1,0));
    while(n){
        int d=path[--n]-g.pos;
        assert(maze_move(&g,d%9,d/9));
    }
    assert(g.finished && !maze_move(&g,-1,0));
}

int main(void)
{
    test_adventures();
    assert(round_gap(355,5)==10 && round_index(359,8)==0);
    assert(peg_jump((1<<9)|1,9,1)==2);
    for(int k=POD_ORBIT;k<=POD_PINS;k++)
        for(unsigned seed=1;seed<=64;seed++) test_action(k,seed);
    assert(echo_pad(0,0)<0 && echo_pad(-10,10)<0 && echo_pad(110,110)<0);
    assert(echo_pad(0,-95)<0 && echo_pad(-65,2)<0);
    for(int pad=0;pad<4;pad++)
        assert(echo_pad(pad%2?59:-59,pad<2?-59:59)==pad);
    pod_game_t game={.cells={1,1,0,2,2}};
    tris_play(&game,8);
    assert(tris_result(game.cells)==2);
    game=(pod_game_t){.cells={1,1,0,0,2}};
    tris_play(&game,2);
    assert(tris_result(game.cells)==1);
    for(unsigned seed=1;seed<=1024;seed++){
        test_puzzles(seed);
        test_maze(seed);
        pod_game_t g={.seed=seed};
        pairs_make(&g);
        for(int i=0;i<12;i++){
            if(!g.cells[i])continue;
            int j=i+1;
            while(j<12 && g.cells[j]!=g.cells[i])j++;
            assert(j<12);
            pairs_play(&g,i,0);
            pairs_play(&g,j,50);
            pairs_hide(&g);
        }
        assert(g.finished && g.score==6);
        for(int i=0;i<9;i++){
            lights_flip(&g,i);
            assert(lights_left(&g)>=3);
            lights_flip(&g,i);
            assert(lights_left(&g)==0);
        }
    }
    puts("1024 mazes and puzzle sets, 320 action wins and losses, IMU, pairs, lights, Eco and tris OK");
}
