/* Menu miniatures. Paint in the existing landscape scratch buffer, then crop
 * each 76 x 26 illustration inside the same stepped frame as the adventures. */
#pragma once
#include "pod_landscape.h"

static const enum deck_page px_groups[]={POD_FOX,TRIS,POD_ORBIT,POD_RINGS};

static void cover_sky(brush_t p,uint32_t top,uint32_t bottom)
{
    for(int y=0;y<27;y++) px_box(p,0,y,76,1,px_mix(top,bottom,y*10));
}

static void cover_stars(brush_t p,uint32_t seed)
{
    for(int i=0;i<36;i++) {
        int x=pod_random(&seed,76), y=pod_random(&seed,27);
        px_star(p,x,y,i%13?0:1,i%3?0x9ca8ff:0xfff8ca);
    }
}

static void cover_eyes(brush_t p,int x,int y,int gap)
{
    for(int s=-1;s<=1;s+=2) {
        px_box(p,x+s*gap-1,y-1,2,4,0x211532);
        px_box(p,x+s*gap-1,y-1,1,1,0xffffff);
    }
    px_box(p,x-1,y+2,3,1,0x482239);
}

static void cover_star(brush_t p,int x,int y,int scale)
{
    static const char *const rows[]={
        ".....#.....","....#y#....","....#y#....","####yyy####","#yyyyyyyyy#",
        ".#yyyyyyy#.","..#yyyyy#..","..#yyoyy#..",".#yo###oy#.",".###...###."
    };
    for(int v=0;v<10;v++) for(int u=0;u<11;u++) {
        char c=rows[v][u];
        if (c!='.') px_box(p,x+(u-5)*scale,y+(v-5)*scale,scale,scale,
                          c=='#'?0x55214a:c=='y'?0xffdf55:0xff9538);
    }
    px_box(p,x-3*scale,y-scale,2*scale,scale,0xffffbf);
}

static void cover_gem(brush_t p,int x,int y,int r,uint32_t shadow,uint32_t face)
{
    px_dot(p,x,y+1,r+1,0x171632);
    px_dot(p,x,y,r,shadow);
    px_dot(p,x,y-1,r-1,face);
    px_box(p,x-r/2,y-r/2,3,2,0xfffff4);
    px_box(p,x-r/2-1,y-r/2+2,1,1,0xfffff4);
}

static void cover_cat(brush_t p,int x,int y,uint32_t c,int s)
{
    const uint32_t outline=0x291e3c;
    for(int d=-1;d<=1;d+=2) {
        for(int j=0;j<8;j++) {
            int u=x+d*(9-j/2);
            px_box(p,u-j/2-1,y-11+j,j+3,1,outline);
            if(j>1) px_box(p,u-j/2,y-11+j,j+1,1,j<5?c:0xff8f91);
        }
    }
    px_oval(p,x,y+2,12,10,outline);
    px_oval(p,x,y+2,10,9,c);
    px_oval(p,x+s*2,y+7,6,3,0xffedd6);
    cover_eyes(p,x+2*s,y+1,4);
    px_box(p,x-2+2*s,y+3,4,2,0xff8278);
    for(int i=-1;i<=1;i+=2) px_box(p,x+8*i-1,y+4,3,1,0xff7992);
}

static void cover_classic(brush_t p,enum deck_page game)
{
    const uint32_t ink=0x181536;
    switch(game) {
    case TRIS:
        cover_sky(p,0x291862,0xff6a86);
        for(int y=0;y<27;y++)
            px_box(p,0,y,44-y/2,1,px_mix(0x103576,0x23cea9,y*10));
        for(int i=0;i<8;i++) {
            px_line(p,38,12,i*17-22,27,1,0x624697);
            px_line(p,38,12,i*17-22,0,1,0x564087);
        }
        px_line(p,44,0,31,26,2,0xffe78e);
        for(int layer=0;layer<3;layer++) {
            int offset=layer==1?2:0,w=layer==0?9:5;
            uint32_t c=layer==0?ink:layer==1?0x128f8b:0x79ffdf;
            px_line(p,17,7+offset,29,19+offset,w,c);
            px_line(p,29,7+offset,17,19+offset,w,c);
        }
        px_box(p,15,5,4,1,0xe6fff5); px_box(p,27,5,4,1,0xe6fff5);
        px_dot(p,52,14,12,ink);
        px_dot(p,52,14,10,0xc33669); px_dot(p,52,12,10,0xff879c);
        px_dot(p,52,13,5,ink);
        px_box(p,47,5,5,2,0xffe7d2);
        px_star(p,8,15,3,0xfffaaa); px_star(p,67,7,3,0xffffde);
        break;
    case ECHO: {
        static const uint32_t colors[]={0x53ffb2,0xff507d,0x6a9bff,0xffd536};
        cover_sky(p,0x151036,0x8037bc);
        for(int i=0;i<19;i++) {
            int h=4+(i*11%13);
            for(int j=0;j<h;j+=3)
                px_box(p,i*4,24-j,3,2,px_mix(0x6641e1,colors[i%4],j*16));
        }
        px_dot(p,38,13,14,ink);
        for(int v=-11;v<=11;v++) for(int u=-11;u<=11;u++) {
            int d=u*u+v*v;
            if(d>132 || !u || !v) continue;
            uint32_t c=colors[(v>0?2:0)+(u>0)];
            p[v+13][u+38]=px565(d>104?px_mix(c,ink,96):c);
        }
        px_dot(p,38,13,4,ink); px_star(p,38,13,2,0xffffff);
        for(int i=0;i<2;i++) {
            int x=i?59:14,y=i?4:6;
            px_box(p,x,y,2,8,0xffffff); px_box(p,x,y,5,2,0xffffff);
            px_oval(p,x-2,y+8,2,1,0xffffff);
        }
        break;
    }
    case MAZE:
        cover_sky(p,0x063b50,0x23575a);
        for(int i=0;i<2;i++) {
            int x=i?48:0;
            for(int j=0;j<2;j++) {
                uint32_t c=j?0x84dc73:0x219467;
                int h=j?2:5;
                px_box(p,x,2,26,h,c); px_box(p,x+6,10,16,h,c);
                px_box(p,x,18,16,h,c); px_box(p,x+22,18,7,h,c);
                px_box(p,x+5,3,4,j?0:11,c); px_box(p,x+15,11,4,j?0:12,c);
            }
        }
        px_oval(p,37,24,12,2,ink);
        for(int i=-1;i<=1;i+=2) {
            px_box(p,34+i*5,1,6,12,ink); px_box(p,35+i*5,2,4,10,0xfff2d5);
            px_box(p,36+i*5,4,2,6,0xff8798);
        }
        px_oval(p,37,16,11,9,ink); px_oval(p,37,16,9,7,0xfff5df);
        cover_eyes(p,38,15,4);
        px_box(p,32,22,12,3,0xf66959);
        cover_star(p,63,12,1);
        break;
    case PAIRS:
        cover_sky(p,0x97497b,0xffb6b1);
        for(int i=0;i<20;i++) px_dot(p,i*13%76,i*i%26,1,0xffdec9);
        cover_cat(p,21,15,0xffa148,1);
        cover_cat(p,55,15,0xfff2d7,-1);
        px_box(p,33,3,4,5,0xff3f6b); px_box(p,39,3,4,5,0xff3f6b);
        for(int i=0;i<6;i++) px_box(p,32+i,5+i,12-2*i,1,0xff3f6b);
        px_box(p,34,4,2,1,0xffffff);
        break;
    case LIGHTS:
        cover_sky(p,0x211453,0xc26094);
        cover_stars(p,81);
        for(int i=0;i<13;i++) {
            int top=11+i*17%11;
            px_box(p,i*6,top,6,27-top,i%2?0x201e50:0x383273);
            for(int j=top+2;j<26;j+=4) px_box(p,i*6+2,j,2,2,0xffbd66);
        }
        px_dot(p,38,11,14,0xd66a48);
        px_dot(p,38,11,11,0xffb634);
        px_dot(p,38,11,9,0xffea65);
        px_box(p,33,18,11,5,0xffe059); px_box(p,34,21,9,6,ink);
        px_box(p,35,22,7,1,0xa9d3dd); px_box(p,35,24,7,1,0xa9d3dd);
        px_box(p,34,4,6,2,0xffffc9); cover_eyes(p,38,11,4);
        for(int s=-1;s<=1;s+=2) {
            px_line(p,38+s*16,10,38+s*20,10,2,0xfff794);
            px_line(p,38+s*14,5,38+s*17,2,2,0xfff794);
        }
        break;
    case REACT:
        cover_sky(p,0x273b98,0x7fd9ff);
        for(int i=0;i<10;i++) px_box(p,i*29%60,2+i*13%24,6+i*2,1,0xc1faff);
        for(int s=-1;s<=1;s+=2) for(int j=0;j<4;j++) {
            int w=18-j*3;
            px_box(p,s==1?46:30-w,7+j*4,w,3,j%2?0xb0f2ff:0xffffff);
        }
        px_box(p,34,1,9,4,ink); px_box(p,35,1,7,2,0xffd467);
        px_dot(p,38,14,12,ink); px_dot(p,38,14,10,0xf45662); px_dot(p,38,14,8,0x28225c);
        for(int j=0;j<8;j++) {
            px_box(p,40-j,6+j,3+j/2,1,0xfff456);
            px_box(p,37-j/3,14+j,8-j,1,0xffbc28);
        }
        break;
    default: break;
    }
}

static void cover_action(brush_t p,enum deck_page game)
{
    const uint32_t ink=0x171431;
    switch(game) {
    case POD_ORBIT:
        cover_sky(p,0x14144d,0x8e47a4);
        cover_stars(p,38);
        px_dot(p,38,13,12,ink); px_dot(p,38,13,11,0xdf6058);
        px_dot(p,36,11,9,0xffaf42);
        px_oval(p,36,7,6,2,0xffde80);
        px_line(p,17,21,59,5,4,0x9553a6);
        px_line(p,17,20,59,4,2,0xffefd2);
        px_line(p,4,4,16,10,2,0x43b5fc);
        px_dot(p,17,10,3,0x8efcfe); px_dot(p,17,10,1,0xffffff);
        px_star(p,65,16,3,0xffed94);
        break;
    case POD_SHIELD:
        cover_sky(p,0x594895,0xf9ae8c);
        for(int s=-1;s<=1;s+=2) {
            int x=38+26*s;
            px_box(p,x-4,9,9,18,0x4a396f);
            px_box(p,x-3,11,2,15,0x72528b);
            for(int j=0;j<7;j++) px_box(p,x-j,3+j,2*j+1,1,0x852f51);
            px_box(p,x-1,12,2,4,0xffd489);
            px_box(p,38+s*30-9,19,18,7,0x352856);
            for(int j=0;j<4;j++) px_box(p,38+s*30-9+j*5,17,3,3,0x352856);
            px_line(p,38-14*s,23,38+18*s,3,4,ink);
            px_line(p,38-14*s,23,38+18*s,3,2,0xc0eaff);
        }
        for(int i=0;i<24;i++) {
            int w=i<4?5+i*2:i<14?11:24-i;
            px_box(p,38-w,i+1,2*w+1,1,ink);
            if(i>0 && w>1) px_box(p,39-w,i+1,2*w-1,1,0xffb937);
            if(i>2 && w>3) {
                px_box(p,41-w,i+1,2*w-5,1,0x1848a1);
                px_box(p,41-w,i+1,w-3,1,0x35a6d8);
            }
        }
        px_star(p,38,12,6,0xfff7a8);
        break;
    case POD_BOUNCE:
        cover_sky(p,0x15234a,0x1784a9);
        for(int i=0;i<8;i++) {
            px_box(p,i*11,0,9,4,i%2?0x9f60d7:0xff7c9a);
            if(i<2 || i>=5) px_box(p,i*11,6,9,4,0x48cecf);
        }
        for(int i=0;i<10;i++) px_dot(p,10+i*2,9+i,1,0xfeedcd);
        for(int j=0;j<4;j++) px_line(p,31+j*4,20,44+j*2,9,3,0xfe7380);
        cover_gem(p,46,10,7,0xda4d41,0xffad33);
        px_box(p,18,20,28,7,ink); px_box(p,19,21,26,4,0xeb447a);
        px_box(p,21,21,22,2,0xffb7ac);
        px_star(p,58,14,3,0xfffb84);
        break;
    case POD_LANES:
        cover_sky(p,0xeb466d,0xffca74);
        px_dot(p,38,10,9,0xffed83);
        for(int y=0;y<18;y++) {
            int w=7+y*2;
            px_box(p,0,y+9,76,1,0x236b67);
            px_box(p,38-w,y+9,2*w+1,1,0x282044);
            for(int s=-1;s<=1;s+=2) {
                px_box(p,36+s*w,y+9,5,1,(y/4)%2?0xfef5cf:0xea3c5a);
                if (y%7>2) px_box(p,37+s*w/2,y+9,2,1,0xfaf5e0);
            }
        }
        for(int i=0;i<4;i++) for(int j=0;j<3;j++)
            for (int s=0;s<2;s++) px_box(p,s*60+4*i,4*j,4,4,(i+j)%2?ink:0xffffff);
        px_box(p,29,6,19,9,ink); px_box(p,31,7,15,7,0x60deff);
        px_box(p,30,12,17,3,0x2d4376); px_line(p,32,12,37,7,2,0xc5fcff);
        px_box(p,24,14,29,11,ink); px_box(p,26,15,25,7,0xf93e46);
        px_box(p,32,14,13,4,0xff8751);
        px_box(p,36,14,4,6,0xffe6c6);
        for(int s=-1;s<=1;s+=2) px_box(p,36+s*10,17,5,3,0xfff679);
        px_box(p,31,20,15,3,ink);
        break;
    case POD_PINS:
        cover_sky(p,0x381e65,0xee7bb4);
        for(int i=0;i<76;i+=6) {
            px_line(p,i,0,38,13,2,0x884a99);
            px_line(p,i,26,38,13,2,0xc15790);
        }
        for(int i=0;i<10;i++) {
            int x=38+(int)(cosf(.628319f*i)*19),y=13+(int)(sinf(.628319f*i)*10);
            px_line(p,38,13,x,y,2,0xfff5e4);
            px_dot(p,x,y,3,ink);
            px_dot(p,x,y,2,i%2?0x5ffadb:0xffcc48);
        }
        cover_gem(p,38,12,9,0xd55947,0xffbf4f);
        cover_eyes(p,38,12,4);
        px_star(p,8,10,3,0xffef8b); px_star(p,67,16,3,0x7afffa);
        break;
    default: break;
    }
}

static void cover_puzzle(brush_t p,enum deck_page game)
{
    const uint32_t ink=0x1e1439;
    switch(game) {
    case POD_RINGS:
        cover_sky(p,0x4f1853,0xff9947);
        px_dot(p,38,10,16,0xffcf5a);
        for(int s=-1;s<=1;s+=2) {
            int x=38+s*26;
            for(int i=0;i<4;i++) {
                px_box(p,x-4-i*3,8+i*5,9+i*6,5,0x582552);
                px_box(p,x-4-i*3,8+i*5,9+i*6,1,0xffb555);
            }
            px_star(p,x,5,3,0xf9f4ab);
        }
        for (int i=0;i<3;i++) {
            int radius=12-4*i;
            px_dot(p,38,13,radius,ink);
            px_dot(p,38,13,radius-1,i==0?0xffbe40:i==1?0x53ebc5:0xff6399);
            px_dot(p,38,13,radius-3,ink);
            int x=i==0?38:i==1?30:42, y=i==0?2:13;
            px_box(p,x-1,y-1,3,3,ink);
        }
        px_star(p,38,13,3,0xfef293);
        break;
    case POD_KNOTS:
        cover_sky(p,0x19205b,0x5452a8);
        cover_stars(p,322);
        for(int i=0;i<5;i++) {
            static const int x[]={6,22,56,70,42,6}, y[]={18,5,21,6,4,18};
            px_line(p,x[i],y[i],x[i+1],y[i+1],1,0x7eedff);
            px_dot(p,x[i],y[i],2,0x45e2fa); px_star(p,x[i],y[i],3,0xffffff);
        }
        cover_star(p,38,14,2);
        cover_eyes(p,39,13,3);
        break;
    case POD_RECALL:
        cover_sky(p,0x303875,0xea8795);
        cover_stars(p,722);
        for (int s=-1;s<=1;s+=2) {
            int x=38+22*s;
            px_box(p,x-8,4,16,21,ink);
            px_box(p,x-7,5,14,18,s<0?0xffebad:0x9aedf4);
            if (s<0) {
                px_box(p,x-1,9,3,10,ink); px_box(p,x-3,10,3,2,ink);
                px_box(p,x-3,18,7,2,ink);
            } else {
                for(int j=0;j<3;j++) px_box(p,x-4,9+4*j,8,2,ink);
                px_box(p,x+2,10,2,4,ink); px_box(p,x-4,14,2,4,ink);
            }
        }
        px_oval(p,38,16,12,11,ink);
        px_oval(p,38,16,10,10,0xa84c34);
        px_oval(p,38,21,6,6,0xffc584);
        for(int s=-1;s<=1;s+=2) {
            px_box(p,36+s*8,3,5,8,0xaa543e);
            px_dot(p,38+s*5,12,6,0xffcd86);
            px_dot(p,38+s*5,12,4,0xfff4ce);
            px_dot(p,38+s*4,12,3,ink);
            px_dot(p,37+s*4,11,1,0xffffff);
        }
        px_box(p,36,15,5,2,0xffa121); px_box(p,37,17,3,2,0xffa121);
        break;
    case POD_PEGS:
        cover_sky(p,0x116c75,0x78cd91);
        for(int i=0;i<16;i++) px_dot(p,i*27%76,i*i%26,i%4+1,0x34896f);
        px_oval(p,38,21,27,9,0x64344c);
        px_oval(p,38,19,27,8,0xf4b564);
        px_oval(p,38,19,25,6,0xb26b45);
        for(int i=0;i<5;i++) px_oval(p,18+i*10,19,4,2,ink);
        cover_gem(p,26,14,7,0xab285d,0xff639b);
        cover_gem(p,50,14,7,0x153dbb,0x5ebfff);
        cover_gem(p,38,10,9,0x09636c,0x4df8c4);
        px_star(p,11,8,3,0xfffdaf); px_star(p,62,7,2,0xfff994);
        break;
    case POD_SONAR:
        cover_sky(p,0x0998ad,0x172b6a);
        for(int i=0;i<10;i++) {
            int x=i*31%76,y=22-i*7%21;
            px_dot(p,x,y,2,0x89edee); px_dot(p,x,y,1,0x2488ac);
        }
        px_box(p,32,3,4,9,ink); px_box(p,32,2,10,4,ink);
        px_box(p,33,3,8,2,0xffb648); px_box(p,33,5,2,4,0xffb648);
        px_box(p,14,9,5,13,ink); px_box(p,15,10,3,11,0xff753d);
        px_box(p,18,14,6,4,ink);
        px_oval(p,36,16,16,10,ink);
        px_oval(p,36,16,14,8,0xff8530);
        px_oval(p,36,14,13,6,0xffde44);
        px_dot(p,41,15,6,ink); px_dot(p,41,15,4,0x2a97c4);
        px_dot(p,40,13,1,0xdcfeff); px_box(p,27,14,5,2,ink);
        for(int i=0;i<3;i++) {
            px_line(p,55+i*5,10-i,58+i*5,15,2,0x78ffd8);
            px_line(p,58+i*5,15,55+i*5,20+i,2,0x78ffd8);
        }
        break;
    default: break;
    }
}
