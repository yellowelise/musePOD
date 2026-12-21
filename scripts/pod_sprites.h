/* Original sprites. One logical pixel is two pixels on the round display. */
#pragma once
#include "pod_covers.h"

static const char *const px_fox[]={
    ".........#....#....",
    "........#f#..#f#...",
    "........#fr##rf#...",
    "........#offffo#...",
    "..###..#offfffff#..",
    ".#wwf#.#ff#ff#ff#..",
    ".#wfff##fw#ww#ww##.",
    "..#fofff#www#www#..",
    "...#offff#wwwww#...",
    "....#oooooffww#....",
    ".....##o######.....",
    NULL};
static const char *const px_fish[]={
    ".........###......",
    ".......##fff#.....",
    "....###orrrr##....",
    "#..#oowwfffffw#...",
    "#f#oorwwffffwws#..",
    "#ffoowwffffw##w#..",
    "#foorwwffffw#w##..",
    "#f#oorwwwffwwwwff#",
    "#..#oooowwwwwww#..",
    "....##roooooo##...",
    "......#######.....",
    NULL};
static const char *const px_ship[]={
    "........w........",
    ".......wbw.......",
    ".......wbw.......",
    "......wwwww......",
    "......wbbbw......",
    ".....wbcbbbw.....",
    "..a..wccccbw..a..",
    "..awwweeeewwwwa..",
    ".awwwwwwwwwwwwwa.",
    "awbbwwssssswwbbwa",
    "ww...aafffaa...ww",
    "......rfyfr......",
    ".......fyf.......",
    "........y........",
    NULL};
static const char *const px_frog[]={
    "...####...####...",
    "..#llll#.#llll#..",
    ".#lw##wl#lw##wl#.",
    ".#lw##wlllw##wl#.",
    ".#glllllllllllg#.",
    "#glpplllllllpplg#",
    "#gllll#####llllg#",
    ".#ggllyyyyyllgg#.",
    "..#gglywywylgg#..",
    ".#lggyyyyyyyggl#.",
    ".##gl#######lg##.",
    NULL};
static const char *const px_penguin[]={
    ".......yyy.......",
    "......yyyyy......",
    ".....rrrrrrr.....",
    "....rrrppprrr....",
    "...rrrpppprrrr...",
    "...wwwwwwwwwww...",
    "...##wwwwwww##...",
    "...#ww#www#ww#...",
    "...#ww#wyw#ww#...",
    "...#wwwyyywww#...",
    "...#rrrrrrrrr#...",
    "..##wwwwwwwww##..",
    ".##swwwwwwwwws##.",
    "...##swwwwws##...",
    "...yy#######yy...",
    NULL};
static const char *const px_idol[]={
    ".yyyyy.....yyyyy.",
    ".yffyyyyyyyyyffy.",
    ".yfffoofffoooffy.",
    "..yoyyyyyyyyyoy..",
    "..yo###fyf###oy..",
    "..yo#l#fyf#l#oy..",
    "..yoooooyoooooy..",
    "...oyyyfffyyyo...",
    "...oy#######yo...",
    "...oyyyyyyyyyo...",
    "....ooooooooo....",
    NULL};

static void px_actor(brush_t p,enum deck_page game,int x,int y,int scale,int phase)
{
    static const char *const *const sprites[]={px_fox,px_fish,px_ship,px_frog,px_penguin,px_idol};
    static const int heights[]={11,11,14,11,15,11};
    static const char keys[]="#wsofrpylgbcea";
    static const uint32_t ink[]={0x191733,0xfffcf1,0xa0c0dc,0xc44226,0xff8938,0xf54552,0xff99a1,
                                0xffdc5c,0xa8f559,0x33af6c,0x55ccee,0x2479c9,0x193274,0xff5874};
    int index=game-POD_FOX;
    const char *const *rows=sprites[index];
    int top=y-heights[index]*scale/2;
    if (game==POD_SKI) {
        px_box(p,x-10*scale,y+7*scale,8*scale,scale,0xe73961);
        px_box(p,x+2*scale,y+7*scale,8*scale,scale,0xe73961);
    }
    if (game==POD_FOX) {
        for(int i=0;i<2;i++) {
            int foot=x+(i?3:-2)*scale;
            px_box(p,foot+(phase?1:-1)*scale,top+10*scale,scale*2,scale*2,0x241733);
        }
    }
    for (int j=0;rows[j];j++) {
        const char *row=rows[j];
        int left=x-(int)strlen(row)*scale/2;
        for(int i=0;row[i];i++) {
            if (row[i]=='.') continue;
            const char *match=strchr(keys,row[i]);
            uint32_t c=ink[match-keys];
            if (game==POD_FROG && phase && (j==2 || j==3)) c=j==2?0xa8f559:0x191733;
            if (game==POD_SPACE && phase && j>11) c=0x75faff;
            px_box(p,left+i*scale,top+j*scale,scale,scale,c);
        }
    }
}

static void px_reef_branch(brush_t p,int x,int y,int dir)
{
    for (int j=0;j<85;j++) {
        int row=y+dir*j;
        if(row<47 || row>183) break;
        px_box(p,x-7,row,15,1,0x733779);
        px_box(p,x-6,row,8,1,0xe34f88);
        px_box(p,x-4,row,2,1,0xff9f85);
    }
    for(int s=-1;s<=1;s+=2) {
        int y1=y+dir*(s<0?17:28);
        if (y1<48 || y1>182) continue;
        px_line(p,x,y1,x+s*10,y1-dir*7,6,0xff7185);
        px_line(p,x+s*10,y1-dir*7,x+s*10,y1-dir*13,5,0xff7185);
        px_dot(p,x+s*10,y1-dir*14,3,0xffc48f);
    }
    px_dot(p,x,y,7,0xff7086);
    px_dot(p,x-2,y-dir*2,4,0xffae93);
}

static void px_block(brush_t p,int l,int y,int w,int level)
{
    uint32_t c=level%2 ? 0x27b2a1 : 0x328aaa;
    px_box(p,l,y,w,10,0x292041);
    px_box(p,l+1,y+1,w-2,7,c);
    px_box(p,l+1,y+1,w-2,2,0x84f1ce);
    for(int i=6;i<w-3;i+=10) {
        px_box(p,l+i-2,y+4,5,3,0x156074);
        px_box(p,l+i,y+4,1,2,0xffd164);
    }
}

static void px_motion(landscape_t *layers,const adventure_t *a)
{
    brush_t p=layers->frame;
    memcpy(layers->frame,layers->sky,sizeof(layers->frame));
    int age=(int)(a->age%1000000),phase=age/130%2;
    int x=(int)a->x,y=(int)a->y,ob=(int)a->obstacle;
    int bob=(int)(2*sinf(age*.005f));
    switch(a->kind) {
    case POD_FOX:
        for(int i=0;i<11;i++) {
            int u=(i*41+234-age/37%234)%234;
            px_star(p,u,87+(i*31+age/80)%66,i%3?1:2,0xffdd85);
            px_box(p,(i*23+234-age/12%234)%234,164,5,2,0xfff29b);
        }
        px_oval(p,x,161,15,3,0x271934);
        px_box(p,ob-8,144,16,18,0x3c1f3a);
        px_box(p,ob-6,146,11,14,0xae4a39);
        px_box(p,ob-6,147,3,13,0xe57c38);
        px_line(p,ob+2,154,ob+10,146,4,0x592538);
        px_oval(p,ob,144,9,4,0xffb348);
        px_oval(p,ob,144,5,2,0xb25438);
        px_box(p,ob-7,139,5,4,0xffdf62);
        if (a->started && y>=150)
            for(int i=0;i<4;i++) px_dot(p,x-18-(age/14+i*6)%20,157-i,1+i%2,0xf4af6e);
        px_actor(p,a->kind,x,y-(a->started?0:bob),2,phase);
        break;
    case POD_REEF:
        for(int i=0;i<13;i++) {
            int u=14+(i*53)%204+bob,v=178-(age/39+i*i*7+37*i)%119;
            px_dot(p,u,v,3,0x7ee6e8); px_dot(p,u,v,2,0x2297bb);
            px_box(p,u-1,v-1,2,1,0xfcffff);
        }
        px_reef_branch(p,ob,a->gap-43,-1);
        px_reef_branch(p,ob,a->gap+43,1);
        for(int i=0;i<4;i++) px_dot(p,x-19-(age/35+i*6)%22,y-4+i*3,1+i%2,0xa6f7ec);
        px_actor(p,a->kind,x,y+(a->started?0:bob),2,phase);
        break;
    case POD_SPACE: {
        int rx,ry;
        adv_rock(a,&rx,&ry);
        for(int i=0;i<15;i++) px_star(p,17+i*37%202,52+(age/16+i*21)%130,i%2,0xe6ecff);
        if(a->effect>0 && a->hit) px_line(p,117,118,a->fx,a->fy,2,0x8afaff);
        if(a->effect>0 && !a->hit && !a->pause) px_line(p,117,118,a->fx,a->fy,1,0xff8a82);
        if(!a->over) {
            px_line(p,rx,ry,rx+(rx-117)/4,ry+(ry-118)/4,6,0xff783f);
            px_dot(p,rx,ry,12,0xffbc4d);
            px_dot(p,rx,ry,10,0x993755);
            px_dot(p,rx-2,ry-2,8,0xe26e52);
            px_dot(p,rx+2,ry+3,4,0x90314f);
            px_dot(p,rx-4,ry-4,3,0xb34144);
        }
        px_actor(p,a->kind,117,118+bob,ob<44?1:2,phase);
        break;
    }
    case POD_FROG:
        for(int i=0;i<4;i++) {
            int u=a->insects[i][0], v=adv_insect_y(a,i);
            bool gold=i==a->target;
            px_dot(p,u,v,12+phase,gold?0xcc914b:0x663b83);
            px_dot(p,u,v,9,gold?0xffca50:0xb664cd);
            for(int d=-1;d<=1;d+=2) px_oval(p,u+6*d,v-4-phase*3,5,3,0xfff4e3);
            px_oval(p,u,v,4,6,0x332448);
            px_dot(p,u,v+3,4,gold?0xfff681:0xff91dc);
            if(gold) px_star(p,u,v-14,4,0xfff17b);
        }
        px_oval(p,117,168,34,8,0x123450);
        px_oval(p,117,165,33,7,0x54bd65);
        if(a->effect>130 && !a->pause) px_line(p,117,155,a->fx,a->fy,3,0xff8f97);
        px_actor(p,a->kind,117,153+bob/2,2,age%3200<140);
        px_box(p,83,179,68,3,0x132745);
        px_box(p,83,179,68*ob/(2250-90*(a->score<12?a->score:11)),3,0xffde65);
        break;
    case POD_SKI:
        for(int i=0;i<3;i++) {
            int u=117+(i-1)*48;
            if (a->gap==i) {
                px_dot(p,u,ob-9,11,0x672c69);
                px_dot(p,u,ob-9,9,0xfb7227);
                px_star(p,u,ob-9,7,0xffff80);
            } else {
                px_oval(p,u,ob,16,4,0x5987c1);
                px_pine(p,u,ob,36,0x12405d,0x176c69,true);
            }
        }
        for(int i=0;i<40;i++) px_box(p,11+i*37%213,48+(i*61+age/17)%132,2,2,0xffffff);
        px_oval(p,x,170,21,4,0x6a9cce);
        for(int i=-1;i<=1;i+=2) px_line(p,x+i*11,169,x+i*15,184,3,0xf0ffff);
        px_actor(p,a->kind,x,155,2,phase);
        break;
    case POD_TOWER:
        for(int i=0;i<16;i++) px_box(p,15+i*39%201,172-(age/28+i*39)%115,2,3,0xffda73);
        for(int i=0;i<=a->score;i++) px_block(p,a->left[i],166-10*i,a->span[i],i);
        if (!a->over) {
            int base=156-10*a->score;
            px_block(p,x,base,a->width,a->score+1);
            int scale=base>80?2:1;
            px_actor(p,a->kind,x+a->width/2,base-6*scale,scale,phase);
        } else if(a->won) px_actor(p,a->kind,a->left[10]+a->width/2,58,1,0);
        break;
    default: break;
    }
    if(a->effect>0) {
        int d=(320-a->effect)/8;
        for(int i=0;i<10;i++) {
            float angle=i*.628319f;
            px_star(p,a->fx+(int)(cosf(angle)*d),a->fy+(int)(sinf(angle)*d)+d*d/110,
                    a->effect/115+1,a->hit?(i%2?0xffe863:0xffffff):0xff7289);
        }
    }
    for(int i=0;i<3;i++) {
        uint32_t c=i<a->lives?0xff5873:0x594167;
        px_box(p,99+i*14,28,8,3,c);
        px_box(p,100+i*14,27,2,1,c); px_box(p,104+i*14,27,2,1,c);
        px_box(p,100+i*14,31,6,1,c); px_box(p,101+i*14,32,4,1,c);
        px_box(p,102+i*14,33,2,1,c);
    }
}

static void px_menu(landscape_t *layers,int group,int count,unsigned medals)
{
    brush_t p=layers->frame;
    for (int y=0;y<PX_SIZE;y++)
        px_box(p,0,y,234,1,px_mix(0x2a2055,0x080f28,y*2));
    uint32_t seed=313;
    for (int i=0;i<190;i++) {
        int x=pod_random(&seed,234),y=pod_random(&seed,234);
        px_star(p,x,y,i%11?0:1,i%3?0x4f4885:0x9588e5);
    }
    px_star(p,70,25,4,0xffcf6c);
    px_star(p,164,25,4,0xffcf6c);
    static const uint32_t tones[]={0x255471,0x633562,0x44408a,0x265969,0x77523e,0x29477a};
    for(int i=0;i<count;i++) {
        int cx=count==5 && i==4?117:i%2?158:76;
        int cy=64+(i/2)*45+(i/4);
        uint32_t tone=tones[(i+group)%6];
        enum deck_page game=px_groups[group]+i;
        if (game>=POD_FOX) px_landscape(layers->sky,game);
        else if (game>=POD_RINGS) cover_puzzle(layers->sky,game);
        else if (game>=POD_ORBIT) cover_action(layers->sky,game);
        else cover_classic(layers->sky,game);
        for(int v=-21;v<21;v++) {
            int cut=abs(v)>13?abs(v)-13:0;
            int radius=38-cut*cut/11;
            for(int u=-radius;u<radius;u++) {
                uint16_t c;
                if (v>=6) c=px565(px_mix(tone,0x101634,(v+21)*6));
                else if (!group) c=layers->sky[54+(v+21)*5][117+u*3];
                else c=layers->sky[v+21][u+38];
                if(v==-21 || v==20 || u==-radius || u==radius-1)
                    c=px565(px_mix(tone,0xffffff,v==-21?100:30));
                p[cy+v][cx+u]=c;
            }
        }
        if(!group) {
            px_actor(p,game,cx,cy-7,i==4?1:2,0);
            if(medals&(1u<<i)) px_star(p,cx+27,cy-11,6,0xffda4c);
        }
    }
}
