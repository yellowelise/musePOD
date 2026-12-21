/* Pixel artwork for the 466px dial. Static layers are painted once. LVGL
 * presents the RGB565 frame with nearest-neighbour scaling. */
#pragma once
#include "pod_adventure.h"
#include <string.h>

enum { PX_SIZE=234 };
typedef uint16_t pixel_field_t[PX_SIZE][PX_SIZE];
typedef struct { pixel_field_t sky, frame; } landscape_t;
typedef uint16_t (*brush_t)[PX_SIZE];

static uint16_t px565(uint32_t c)
{
    return ((c>>8)&0xf800)|((c>>5)&0x07e0)|((c>>3)&0x1f);
}

static uint32_t px_mix(uint32_t a,uint32_t b,int t)
{
    if (t<=0) return a;
    if (t>=256) return b;
    return (((a&0xff00ff)*(256-t)+(b&0xff00ff)*t)>>8&0xff00ff) |
           (((a&0x00ff00)*(256-t)+(b&0x00ff00)*t)>>8&0x00ff00);
}

static void px_box(brush_t p,int x,int y,int w,int h,uint32_t c)
{
    int end=x+w, bottom=y+h;
    if (x<0) x=0;
    if (y<0) y=0;
    if (end>PX_SIZE) end=PX_SIZE;
    if (bottom>PX_SIZE) bottom=PX_SIZE;
    uint16_t color=px565(c);
    for (int j=y;j<bottom;j++)
        for (int i=x;i<end;i++) p[j][i]=color;
}

static void px_oval(brush_t p,int x,int y,int rx,int ry,uint32_t c)
{
    for (int j=-ry;j<=ry;j++) {
        int s=(int)(rx*sqrtf(1.0f-(float)(j*j)/(ry*ry))+.4f);
        px_box(p,x-s,y+j,s*2+1,1,c);
    }
}

static void px_dot(brush_t p,int x,int y,int r,uint32_t c)
{
    px_oval(p,x,y,r,r,c);
}

static void px_line(brush_t p,int x,int y,int u,int v,int w,uint32_t c)
{
    int dx=u-x,dy=v-y,n=abs(dx)>abs(dy)?abs(dx):abs(dy);
    if (!n) n=1;
    for (int i=0;i<=n;i++) px_box(p,x+i*dx/n-w/2,y+i*dy/n-w/2,w,w,c);
}

static void px_star(brush_t p,int x,int y,int s,uint32_t c)
{
    px_box(p,x-s,y,2*s+1,1,c);
    px_box(p,x,y-s,1,2*s+1,c);
    if (s>=3) px_box(p,x-1,y-1,3,3,c);
}

static void px_pine(brush_t p,int x,int y,int h,uint32_t dark,uint32_t light,bool snow)
{
    px_box(p,x-h/18,y-h/2,1+h/9,h/2,dark);
    for (int k=2;k>=0;k--) {
        int d=(k+3)*h/9, top=y-h+k*h/5;
        for (int j=0;j<d;j++) {
            int w=j*2/3;
            px_box(p,x-w,top+j,2*w+1,1,snow && j<d*2/3?0xe4fdff:dark);
            px_box(p,x-w,top+j,w,1,snow && j<d*2/3?0xffffff:light);
        }
    }
}

static void px_hills(brush_t p,int base,int height,uint32_t c,float phase)
{
    for (int i=0;i<PX_SIZE;i++) {
        int y=base+(int)(height*(sinf(i*.042f+phase)+.35f*sinf(i*.103f+phase)));
        px_box(p,i,y,1,PX_SIZE-y,c);
    }
}

static void px_cloud(brush_t p,int x,int y,uint32_t c)
{
    px_oval(p,x,y,21,3,c);
    px_oval(p,x+2,y-3,10,5,c);
    px_oval(p,x-8,y-2,7,4,c);
    px_box(p,x-28,y+1,17,2,c);
}

static void px_coral(brush_t p,int x,int y,int side,uint32_t c)
{
    px_box(p,x-2,y-18,5,21,c);
    px_box(p,x-9,y-12,9,4,c);
    px_box(p,x-10,y-19,4,10,c);
    px_box(p,x,y-7,10,4,c);
    px_box(p,x+7,y-14,4,10,c);
    px_box(p,x+side*2-2,y-23,4,8,c);
}

static void px_peak(brush_t p,int x,int y,int h,uint32_t light,uint32_t dark,uint32_t snow)
{
    for (int j=0;j<h;j++) {
        int w=j*6/5;
        px_box(p,x-w,y+j,w,1,light);
        px_box(p,x,y+j,w+1,1,dark);
        if (j<h/3) {
            px_box(p,x-w,y+j,w/2+1,1,snow);
            px_box(p,x+w/2,y+j,w/2+1,1,snow);
            if (j<h/4) px_box(p,x-w/2-1,y+j,w+3,1,snow);
        }
    }
}

static void px_landscape(brush_t p,enum deck_page game)
{
    static const uint32_t colors[][3]={
        {0x452a79,0xff8081,0xffdd85}, {0x0f5a91,0x24d4cd,0x135287},
        {0x0d1139,0x322264,0x774088}, {0x111749,0x4467ac,0x49b8b2},
        {0x254493,0x84e8f7,0xffebbc}, {0x401b5c,0xe7634f,0xffbb60}
    };
    const uint32_t *sky=colors[game-POD_FOX];
    uint32_t seed=1093u+game;
    for(int y=0;y<PX_SIZE;y++) {
        uint32_t c=y<70?px_mix(sky[0],sky[1],y*256/70):px_mix(sky[1],sky[2],(y-70)*256/65);
        px_box(p,0,y,PX_SIZE,1,c);
    }
    if (game==POD_SPACE || game==POD_FROG || game==POD_FOX) {
        for(int i=0;i<130;i++) {
            int x=pod_random(&seed,234),y=pod_random(&seed,game==POD_SPACE?210:92);
            px_star(p,x,y,i%17==0?2:0,i%4?0x997ed1:0xffe6bd);
        }
    }
    switch (game) {
    case POD_FOX:
        px_dot(p,153,95,34,0xff9e79);
        px_dot(p,153,95,29,0xffcf82);
        px_dot(p,153,95,24,0xfff0ac);
        px_cloud(p,60,78,0xffbc92);
        px_cloud(p,197,97,0xffd69a);
        px_box(p,126,103,54,2,0xffce88);
        px_hills(p,112,14,0xc56579,.4f);
        px_hills(p,126,13,0x82416d,2);
        for(int i=0;i<240;i+=6) px_pine(p,i,151,20+pod_random(&seed,25),0x61365e,0x723a64,false);
        px_hills(p,149,7,0x472953,4);
        for(int i=0;i<240;i+=13) px_pine(p,i,165,21+pod_random(&seed,25),0x38264b,0x452b51,false);
        px_pine(p,22,166,96,0x241e41,0x352148,false);
        px_pine(p,212,166,77,0x221f40,0x322047,false);
        px_box(p,0,162,234,72,0x332448);
        px_box(p,0,162,234,4,0xffd25c);
        px_box(p,0,166,234,5,0xd46647);
        for(int i=0;i<234;i+=4) px_box(p,i,170,4,pod_random(&seed,7),0x84405a);
        break;
    case POD_REEF:
        for(int i=0;i<7;i++) for(int y=42;y<140;y++) {
            int x=i*43-y/3;
            px_box(p,x,y,4+i%3*3,1,px_mix(0x71edda,0x176e99,(y-42)*256/98));
        }
        px_hills(p,143,12,0x136c95,4);
        px_hills(p,162,18,0x124b7e,0);
        for(int i=0;i<248;i+=14) {
            int y=163+pod_random(&seed,24);
            px_coral(p,i,y,i%3-1,i%4?0x153768:0x7365b4);
            px_oval(p,i,y+8,18,12,0x112f5b);
        }
        for(int k=0;k<12;k++) {
            int x=pod_random(&seed,234), y=68+pod_random(&seed,76);
            px_oval(p,x,y,4,2,0x1895ac);
            px_box(p,x-5,y-2,2,5,0x1895ac);
        }
        break;
    case POD_SPACE:
        for(int i=0;i<155;i++) {
            int x=pod_random(&seed,234),y=pod_random(&seed,234);
            px_star(p,x,y,i%12?0:i%3+1,i%3?0x8271bd:0xe9f9ff);
        }
        px_dot(p,179,73,23,0xa36cdc);
        px_dot(p,175,69,20,0xffa0bc);
        px_oval(p,170,61,11,3,0xffd59b);
        px_line(p,146,87,211,59,5,0xdf79ae);
        px_line(p,146,86,211,58,2,0xffddbe);
        px_dot(p,45,161,28,0x4a49a3);
        px_dot(p,52,157,24,0x526adb);
        px_dot(p,60,152,5,0x7986f0);
        break;
    case POD_FROG:
        px_dot(p,159,72,24,0x758ac3);
        px_dot(p,159,72,18,0xfef5b9);
        px_dot(p,166,65,16,0x596fad);
        px_hills(p,116,14,0x2a6084,3);
        px_hills(p,130,9,0x133858,0);
        for(int i=0;i<234;i+=10) px_pine(p,i,132,17+pod_random(&seed,25),0x183f57,0x1a465c,false);
        px_box(p,0,131,234,103,0x155f72);
        for(int i=0;i<84;i++) {
            int x=pod_random(&seed,234),y=132+pod_random(&seed,64);
            px_box(p,x,y,5+pod_random(&seed,19),1,0x23838b);
            if(i%5==0) px_box(p,149+(int)pod_random(&seed,16),y,6+pod_random(&seed,11),1,0x7dc7a2);
        }
        for(int i=0;i<9;i++) {
            int x=i*32-9,y=141+pod_random(&seed,40);
            px_oval(p,x,y,17,5,0x133d57); px_oval(p,x,y-2,16,4,0x2c997a);
            if (i%2) {
                px_oval(p,x,y-6,7,3,0xff7595); px_dot(p,x,y-9,3,0xffc7cf);
            }
        }
        for(int side=0;side<2;side++) {
            int x=side?208:25;
            px_box(p,x-9,45,18,105,0x102748);
            for (int j=0;j<18;j++)
                px_dot(p,x+(int)pod_random(&seed,60)-30,37+pod_random(&seed,31),18,0x122d50);
        }
        break;
    case POD_SKI:
        px_dot(p,146,70,19,0xfff4bd);
        px_cloud(p,65,67,0xd5f7ff);
        px_peak(p,55,60,70,0xb5cfea,0x668ac5,0xf1ffff);
        px_peak(p,174,55,74,0xbdd9ec,0x6889c3,0xffffff);
        px_peak(p,118,71,59,0x82accd,0x5976af,0xeaffff);
        px_box(p,0,99,234,135,0xd2f5ff);
        for (int i=0;i<65;i++) {
            int x=pod_random(&seed,234),y=102+pod_random(&seed,110);
            px_box(p,x,y,2+pod_random(&seed,9),1,0xa1d8f6);
        }
        for (int i=0;i<11;i++) {
            int x=42-5*i,y=105+7*i;
            px_pine(p,x,y,15+i*4,0x2f6199,0x438ab1,true);
            px_pine(p,234-x,y,20+i*4,0x2f6199,0x438ab1,true);
        }
        break;
    case POD_TOWER:
        px_dot(p,65,100,30,0xffdb88);
        px_cloud(p,55,82,0xff9961);
        px_cloud(p,172,78,0xff985b);
        px_peak(p,154,73,115,0xaf4660,0x6a3453,0xffad48);
        px_oval(p,154,79,10,5,0xff882e);
        px_line(p,152,79,137,94,5,0xf64e30);
        px_line(p,137,94,137,108,5,0xf64e30);
        px_line(p,137,108,126,118,4,0xf64e30);
        px_line(p,158,80,164,92,4,0xfa5e29);
        px_line(p,164,92,177,103,4,0xfa5e29);
        px_line(p,152,79,137,94,2,0xffd956);
        px_line(p,158,80,164,92,2,0xffd956);
        px_oval(p,154,77,8,2,0xffdf74);
        px_oval(p,155,69,6,3,0xba4860);
        px_oval(p,149,63,10,4,0xa23a5c);
        px_oval(p,140,56,13,5,0x79335b);
        px_oval(p,129,54,10,4,0x823760);
        px_hills(p,136,13,0x74324e,0);
        px_hills(p,151,13,0x442849,2);
        px_box(p,0,171,234,63,0xe14138);
        for(int i=0;i<110;i++) {
            int x=pod_random(&seed,234),y=170+pod_random(&seed,38);
            px_box(p,x,y,3+pod_random(&seed,15),2,i%2?0xff9637:0xffd35d);
        }
        break;
    default: break;
    }
    /* Leave the native title and controls legible across bright skies. */
    for(int y=0;y<PX_SIZE;y++) {
        int fade=y<53?(53-y)*6:y>175?(y-175)*6:0;
        if(!fade) continue;
        for(int x=0;x<PX_SIZE;x++) {
            uint16_t v=p[y][x];
            uint32_t rgb=((v&0xf800u)<<8)|((v&0x07e0u)<<5)|((v&31u)<<3);
            p[y][x]=px565(px_mix(rgb,0x0e1230,fade));
        }
    }
}
