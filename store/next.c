/* Eight tiles per cart. The transparent index is zero. */
#include <stdio.h>
#include "pod_sprites.h"
static pixel_field_t p;
typedef struct {unsigned color,second;const char *shape;} icon_t;
static const icon_t icons[]={
 {0x42ebff,0xff7844,"....w..../...waw.../...waw.../..waoaw../.wwaoaww./waaaaaaaw/wa.bbb.aw/..b.b.b../....w...."},
 {0xff639b,0x68dafa,"...www.../..wwaaa../..waaaa../...aaa.../........./b.......b/.bb...bb./..bbbbb../...www..."},
 {0x5effae,0x62adff,"...aaa.../.aa...aa./.a....wa./a....w..a/a...w...a/a.......a/.a.bb..a./.aa...aa./...aaa..."},
 {0xbaa0ff,0xffc539,"..bbbbb../.bbaaaaa./bbaaaaaaa/baaoooaaa/baaoooaaa/baaaaaaaa/.baaaaaa./.bbbaaaa./...bbb..."},
 {0x6ba9ff,0xffca53,"aaaaaaaaa/a.......a/a.aaaaa.a/a.a...a.a/aaa.b.a.a/a...b...a/a.aaaaaaa/a.......a/aaaaaaa.a"},
 {0xff7855,0xffd350,"......ww./.....waw./..aaawa../.awaaaab./.aaaooab./..aaaab../...bbb.../.bbbbbbb./bbbbbbbbb"},
 {0x92fa57,0xff8a91,".aaa..bbb/awaaa.bwb/aaoao..b./.aaa...../...aaaaa./.......a./.aaaaaaa./.a......./.aaaaa..."},
 {0xffbd55,0xfc6b95,"....w..../....w..../....w..../....w..../...aaa.../..awaaa../..aaaba../..aabba../...aaa..."},
 {0x9b79ff,0x58ffef,"..aaaa.../.a....a../a..bb..a./a.b..b..a/a.bw.b..a/.a..b...a/..aa...a./......a../..aaaa..."},
 {0xff9b32,0xffe267,"....b..../.b..b..b./..aaaaa../..abbba../bbabbbaab/..abbba../..aaaaa../.b..b..b./....b...."},
 {0xff7299,0x61dffa,"...a.b.../.aaa.bbb./aaaa.bbbb/aaa...bbb/....w..../bbb...aaa/bbbb.aaaa/.bbb.aaa./...b.a..."},
 {0x80eaff,0xdd8cff,"...aaa.../.aa...aa./.a.bbb.a./a.b...b.a/a.b.w.b.a/a.b...b.a/.a.bbb.a./.aa...aa./...aaa..."},
 {0xff625a,0xffed83,"....b..../..b...b../......aw./.....aw../a...aw..a/...aw..../..aw...../.aw....b./....b...."},
 {0xff694d,0x96edff,"........./..aaaaa../..wobob../.awoboba./.aaaaaaa./awaaaaaaw/aaabbbbaa/.oo...oo./.oo...oo."},
 {0xff5979,0xffb548,"....a..../..aa...../....b..../....b..../........./b.......b/.bbbbbbb./.bababab./..bbbbb.."},
 {0xff577d,0xffc295,".aa...aa./awaa.aaaa/awaaaaaaa/aaaaawaaa/wwaawawww/.awwawaa./..aaaaa../...aaa.../....a...."},
 {0xfa5188,0x74f4ff,"bb.....bb/b.......b/b...w...b/a..www..a/aaaaaaaaa/a..www..a/b...w...b/b.......b/bb.....bb"},
 {0xff728f,0x58d3ff,"...aaa.../.aaaaaaa./.aawaaaa./aaaaaaaaa/........./bbbbbbbbb/.bbbbbwb./.bbbbbbb./...bbb..."},
 {0x70ffcf,0xff8647,"...bbb.../....b..b./..aaaaa../.awwwwwa./.awwbwwa./.awwbwwa./.awwwwwa./..aaaaa../........."},
 {0xe49dff,0xffd167,".......bb/......bb./...wwwb../..wwaaa../.waaabaa./.aabaaaa./.aaaaaba./..baaaa../...aaa..."},
 {0x69f5e1,0x389aca,"..www..../..aaa..../..aaa..../..aaaaaaw/..bbbbbbw/..bbbaaaw/........./.......b./.......b."},
 {0xffc949,0xff8a34,"...www.../..w...w../..w...w../.aaaaaaa./.aaaoaaa./.aaaoaaa./.aaaoaaa./.bbbbbbb./........."},
 {0xfea044,0x8ad2ff,"aaaa.bbbb/awwa.bwwb/awwa.bwwb/aaaa.bbbb/........./bbbb.aaaa/bwwb.awwa/bwwb.awwa/bbbb.aaaa"},
 {0xf96878,0xffbd56,"....b..../.b..b..b./..aaaaa../..awaaa../bbaaaoabb/..aaaao../..aaaaa../.b..b..b./....b...."},
 {0xffdf59,0xff9446,"....a..../.a.....a./...aaa.../..awaaa../a.awaaa.a/..aaaaa../...aaa.../...bbb.../...www..."},
 {0x72ffcf,0xff886f,"aa.....aa/aba...aba/aaaaaaaaa/awaaaaaaw/aooaaaooa/aooaaaooa/abbbabbba/.aaaaaaa./..aa.aa.."},
 {0xa285ff,0xffcf53,"....w..../...aaa.../..aaaaa../.aaaaaaa./.aoooooa./.aowowoa./..aaaaa../.aba.aab./aa.bbb.aa"},
 {0x78edc0,0xffa3cc,"...bbb.../..bbbbb../.bbbwbbb./..bbbbb../...bab.../aa..a..aa/.aa.a.aa./..aaaaa../....a...."},
 {0xfe8383,0xffbd57,".aaaaaaa./awwwwwwwa/awoowwwwa/awwoowwwa/awwwowwwa/awwwwoowa/awwwwoowa/awwwwwwwa/.bbbbbbb."},
 {0x90f9ff,0xffba57,"...bbb.../.aa.b.aa./a..aaa..a/a.aawaa.a/.baawaab./a.aaaaa.a/a..aaa..a/.aa.b.aa./...bbb..."}
};
static void glyph(int id,int k,int x,int y,int s){
    icon_t a=icons[id];
    if(id==25 && s==1){
        const char *rows[]={
           "..aa........aa..","..aba......aba..","..abbaaaaaabba..","..aaaaaaaaaaaa..",
           ".aaaaawwaaaaaaa.",".aaaooaaaaooaaa.",".aaaooaaaaooaaa.",".abbaaaooaaabba.",
           "..aaaaawwaaaaa..","...aaawwwwaa....","...aaawwwwaa..a.","...baawwwaab.aa.",
           "...baaaaaaabaaa.","....aa....aa...."};
        for(int j=0;j<14;j++)for(int i=0;i<16;i++){
            char z=rows[j][i];
            if(z=='.')continue;
            if(k==3 && j==5 && z=='o')z='a';
            px_box(p,i,j+1,1,1,z=='a'?a.color:z=='b'?a.second:z=='w'?0xfffce5:0x101532);
        }
        if(k%2)px_box(p,14,9,2,2,a.color);
        return;
    }
    int u=0,v=0;
    for(const char *q=a.shape;*q;q++){
        if(*q=='/') {u=0;v++;continue;}
        if(*q!='.' && *q!=' '){
            unsigned c=*q=='a'?a.color:*q=='b'?a.second:*q=='w'?0xfffce5:0x101532;
            if(id==25 && k==3 && (v==4 || v==5))c=v==4?a.color:0x101532;
            if(id==0 && v>=7 && k%2)c=0xfff499;
            if(*q=='a' && u+v==k*2)c=0xffffff;
            px_box(p,x+(u-4)*s,y+(v-4)*s,s,s,c);
        }
        u++;
    }
}
#include "engine2_covers.h"
int main(void){
    for(int id=0;id<30;id++){
        icon_t a=icons[id];
        unsigned dark=px_mix(0x070b20,a.color,28),deep=px_mix(0x0d0e25,a.second,32);
        cart_cover(id);
        for(int y=0;y<27;y++)fwrite(p[y],2,76,stdout);
        for(int y=0;y<234;y++)px_box(p,0,y,234,1,px_mix(0x080c20,y<120?dark:deep,abs(y-120)*2));
        for(int i=0;i<127;i++)px_star(p,(i*71)%234,(i*17+i*i)%234,i%17?0:1,i%4?0x28325a:0x526088);
        for(int i=0;i<36;i++){
            float r=.174532925f*i;
            int x=117+sin(r)*76,y=118-cos(r)*76;
            px_dot(p,x,y,i%3?0:1,i%3?0x3e456b:px_mix(0x25304a,a.color,90));
        }
        if(id==0||id==3||id==5||id==8||id==9||id==19){
            for(int i=0;i<2;i++){
                int x=i?201:33,y=i?86:151;
                px_dot(p,x,y,15,deep);
                px_dot(p,x-3,y-3,12,px_mix(deep,a.color,39));
                px_dot(p,x-6,y-8,3,px_mix(deep,a.color,59));
                px_line(p,x-19,y+6,x+18,y-5,2,px_mix(dark,a.second,96));
            }
        }
        if(id==13||id==16||id==15||id==29){
            for(int i=0;i<31;i++){
                int x=i*8,top=148-(i*33%46);
                px_box(p,x,top,9,175-top,0x222849);
                for(int v=top+3;v<168;v+=5)px_box(p,x+2,v,3,1,0x53608c);
            }
            for(int y=146;y<=184;y+=8)px_box(p,0,y,234,1,0x273650);
            for(int i=-6;i<=6;i++)px_line(p,117+i*10,146,117+i*25,184,1,0x273650);
        }
        if(id==25||id==26||id==27||id==19||id==14){
            if(id!=26){
                for(int y=54;y<176;y++)px_box(p,0,y,234,1,px_mix(0x151b39,0xec9459,(y-54)*3/4));
                px_dot(p,166,108,19,0xffc682);
                for(int k=0;k<8;k++)px_box(p,13+k*23,80+k*29%62,20,2,0x996071);
            }
            for(int i=0;i<11;i++){
                int x=i*22,h=38+(i*13)%26;
                px_oval(p,x,195,30,h,px_mix(dark,a.color,48));
                px_oval(p,x+7,199,24,h-12,px_mix(deep,a.color,29));
            }
            for(int x=17;x<234;x+=23)if(x<70||x>163)
                px_pine(p,x,172,26+x%32,0x101833,0x244455,false);
            for(int y=177;y<234;y++)px_box(p,0,y,234,1,px_mix(deep,0x080c20,(y-177)*5));
        }
        fwrite(p,1,sizeof p,stdout);
        for(int k=0;k<8;k++){
            memset(p,0,sizeof p);
            glyph(id,k,8,8,1);
            for(int y=0;y<16;y++)fwrite(p[y],2,16,stdout);
        }
    }
}
