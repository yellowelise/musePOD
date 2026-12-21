/* Pixel illustrations for the 76 x 27 Store cards. This file runs only in the
 * asset exporter. The POD gets exactly the same pixels as the web gallery. */
#pragma once
enum { ink=0x17142e, cream=0xfff8d8, white=0xffffff, gold=0xffce42,
       orange=0xff7735, crimson=0xe73655, pink=0xff66bc, sky=0x63d9ff,
       mint=0x65ffbf, lime=0xb3f443, lilac=0xc496ff };
static void rect(int x,int y,int w,int h,int c){px_box(p,x,y,w,h,c);}
static void disc(int x,int y,int r,int c){px_dot(p,x,y,r,c);}
static void bar(int x,int y,int x1,int y1,int w,int c){px_line(p,x,y,x1,y1,w,c);}
static void gleam(int x,int y,int r,int c){px_star(p,x,y,r,c);}
static void skybox(int top,int low){
    for(int y=0;y<27;y+=3)rect(0,y,76,3,px_mix(top,low,y*10));
}
static void arc(int x,int y,int r,int start,int end,int width,int c){
    for(int i=start;i<=end;i++){
        float a=i*.017453293f;
        rect(x+(int)roundf(cosf(a)*r)-width/2,y+(int)roundf(sinf(a)*r)-width/2,width,width,c);
    }
}
static void square(int x,int y,int w,int h,int c){
    rect(x+2,y,w-4,h,c);rect(x,y+2,w,h-4,c);rect(x+1,y+1,w-2,h-2,c);
}
static void digit(int x,int y,int n,int s,int c){
    const char *table[]={"75557","26222","71747","71717","55711","74717","74757","71111","75757","75717"};
    for(int j=0;j<5;j++)for(int i=0;i<3;i++)
        if((table[n][j]-'0')&(4>>i))rect(x+i*s,y+j*s,s,s,c);
}
static void hills(int y,int period,int c){
    for(int x=0;x<76;x++){
        int h=abs((x+period/2)%period-period/2);
        rect(x,y-h,1,16,c);
    }
}
static void cart_cover(int id){
    switch(id){
    case 0: /* Orbit Dodge. A side-on rocket above the limb of a planet. */
        skybox(0x0d1449,0x6841ae);cover_stars(p,62);
        px_oval(p,24,39,48,20,0x61efff);px_oval(p,24,41,48,20,0x197dbf);
        px_oval(p,19,44,41,20,0x2353a0);
        for(int j=-1;j<=1;j++){
            bar(9+abs(j)*9,12+j*4,32,12+j*2,3,orange);
            bar(14+abs(j)*10,12+j*4,33,12+j*2,1,gold);
        }
        for(int s=-1;s<=1;s+=2)for(int j=0;j<9;j++)
            rect(29+j/2,12+s*j,16-j,1,j>5?crimson:orange);
        px_oval(p,41,12,15,6,ink);px_oval(p,41,12,14,5,sky);
        px_oval(p,41,11,13,4,white);
        rect(27,8,4,9,ink);rect(28,9,2,7,lilac);
        disc(43,11,4,0x242058);disc(43,11,3,0x127fb3);rect(42,9,3,2,white);
        for(int j=0;j<7;j++)rect(50+j,8+j/2,1,9-2*(j/2),crimson);
        bar(63,21,74,14,4,orange);cover_gem(p,63,21,4,0x943858,0xe27949);
        break;
    case 1: /* Radial Pong */
        skybox(0x3c134f,0x180f3f);
        for(int i=0;i<9;i++){
            int c=i<3?pink:i<6?gold:mint;
            int x=i*9-2;
            rect(x,1,8,4,c);rect(x,1,8,1,cream);
            if(i!=3 && i!=4){rect(x,7,8,4,c);rect(x,10,8,1,0x944279);}
        }
        for(int i=0;i<6;i++)rect(26+i*3,8+i*2,2,2,0xa18bff);
        bar(40,18,55,8,2,white);cover_gem(p,53,10,4,0xff8427,gold);
        arc(32,-10,34,65,123,6,0x5a209a);
        arc(32,-11,33,65,123,4,pink);
        arc(32,-12,33,65,123,1,cream);
        gleam(60,15,2,cream);
        break;
    case 2: /* Radar Catch */
        rect(0,0,76,27,0x062b35);
        for(int i=0;i<76;i+=6)rect(i,0,1,27,0x095048);
        for(int i=0;i<27;i+=6)rect(0,i,76,1,0x095048);
        for(int i=3;i<32;i+=7)arc(28,20,i,0,360,1,0x348e70);
        for(int i=0;i<21;i++)bar(28,20,54-i/2,19-i,1,px_mix(0x0c5d46,0x4adb6f,i*12));
        bar(28,20,44,0,2,mint);disc(28,20,2,white);
        disc(19,8,3,mint);disc(19,8,1,white);
        arc(50,12,5,0,360,1,gold);disc(50,12,2,orange);
        for(int i=0;i<7;i++)rect(62,4+i*3,i==2?10:4+i%3,2,i==2?gold:0x42c877);
        break;
    case 3: /* Eclipse */
        skybox(0x42164b,0xff8745);
        for(int i=15;i>=10;i--)disc(41,13,i,px_mix(0xff8240,cream,(15-i)*43));
        disc(43,11,10,0x251331);disc(43,11,8,0x18122b);
        gleam(33,7,4,white);gleam(17,5,1,cream);gleam(63,9,2,gold);
        hills(28,24,0x85274e);hills(30,18,0x421638);
        for(int x=0;x<76;x++)rect(x,26-abs(x-38)/4,1,11,0x190f29);
        break;
    case 4: /* Gyro Maze */
        rect(0,0,76,27,0x103044);
        for(int j=0;j<=3;j++){
            int r=5+7*j;
            arc(31,13,r,30+90*j,330+90*j,4,0x126569);
            arc(31,12,r,30+90*j,330+90*j,3,0x44e7b0);
        }
        rect(0,1,11,3,mint);rect(0,2,4,18,mint);rect(0,18,14,3,mint);
        rect(56,7,16,3,mint);rect(69,9,3,17,mint);
        rect(55,20,10,3,mint);rect(61,14,4,9,mint);
        cover_star(p,31,13,1);cover_gem(p,49,12,7,0x9c1947,0xff4966);
        break;
    case 5: /* Turret 360 */
        skybox(0xff5935,0xffdf6a);
        for(int i=0;i<16;i++)rect(i*5,12+i*7%10,5,16,0x8c3541);
        for(int i=0;i<12;i++)rect(i*7,18+i*5%7,7,13,0x371f40);
        bar(28,17,51,6,8,ink);bar(28,16,51,5,4,0x70849b);
        bar(42,9,53,4,7,ink);bar(43,8,52,4,3,0xb6d5e0);
        disc(26,21,11,ink);disc(26,21,9,0x607488);
        rect(14,18,24,6,ink);rect(18,19,14,2,crimson);rect(20,19,7,1,gold);
        rect(8,23,36,4,ink);rect(11,24,29,1,0x989eb4);
        for(int i=0;i<3;i++){bar(54,5,65-i*3,i*6-1,4,gold);bar(54,5,63-i*3,i*5,2,white);}
        break;
    case 6: /* Ring Snake */
        skybox(0x133d3d,0x328260);
        for(int i=0;i<10;i++)rect(i*9,22-i%3*3,6,14,0x174735);
        for(int i=0;i<10;i++){
            int y=16+(int)(5*sin(.7*i));
            disc(3+i*4,y,5,0x133e36);disc(3+i*4,y-1,4,i%2?lime:0x6fd645);
        }
        square(34,3,19,16,ink);square(35,4,17,14,lime);
        rect(37,14,14,3,0xffed96);rect(40,8,3,5,ink);rect(48,8,3,5,ink);
        rect(50,14,8,2,crimson);rect(56,13,3,1,pink);rect(56,16,3,1,pink);
        disc(65,13,5,crimson);disc(69,13,5,crimson);
        rect(66,4,2,5,ink);rect(68,4,5,3,lime);rect(63,10,3,2,cream);
        break;
    case 7: /* Pendulum Lock */
        skybox(0x270f31,0xb35329);
        for(int i=0;i<2;i++){
            int x=i?65:3;
            rect(x,0,8,27,0x572a22);rect(x+1,0,2,27,0xd18a48);
            rect(x-2,2,12,3,0xf5b843);rect(x-2,22,12,3,0x522231);
        }
        arc(31,-19,43,51,113,1,0xffbf57);
        for(int i=0;i<5;i++)rect(17+i*5,19+i%3,2,3,cream);
        bar(29,-2,46,16,5,ink);bar(29,-2,46,16,3,gold);
        disc(30,0,5,ink);disc(30,0,3,gold);
        cover_gem(p,48,16,8,0xa95017,gold);disc(48,16,3,0xcc7518);
        gleam(53,11,2,white);
        break;
    case 8: /* Vortex Collector */
        skybox(0x160d38,0x4c217a);cover_stars(p,78);
        for(int arm=0;arm<3;arm++)for(int i=0;i<90;i++){
            float a=arm*2.0944f+i*.052f;
            int x=38+cosf(a)*(31-.31*i),y=13+sinf(a)*(14-.14*i);
            disc(x,y,1+i/40,px_mix(arm==0?0x4c43e7:0xa938ca,0x83fbff,i*3));
        }
        px_oval(p,38,13,7,4,ink);cover_gem(p,16,9,4,0xe55429,gold);
        cover_gem(p,60,19,3,0x0071c6,sky);gleam(54,4,2,cream);
        break;
    case 9: /* Solar Flare */
        skybox(0x471633,0xb32e27);
        for(int i=0;i<15;i++){
            float a=i*.23f-1.6f;
            bar(5,14,5+cosf(a)*(i%2?29:22),14+sinf(a)*27,4,orange);
        }
        disc(4,13,18,gold);disc(4,13,14,0xffef87);
        disc(14,9,3,0xffb435);disc(5,17,4,gold);
        arc(25,13,23,-34,34,5,0x1e679b);arc(25,13,22,-34,34,2,sky);
        for(int j=0;j<3;j++){
            rect(28+j*4,6+j*7,9,3,gold);rect(31+j*4,6+j*7,5,1,cream);
            rect(57+j*5,17-j*4,7,2,sky);
        }
        gleam(46,12,4,white);
        break;
    case 10: /* Simon Ring */
        skybox(0x291452,0x743578);
        for(int i=0;i<4;i++){
            int c=((int[]){0x41ebac,0x65baff,0xff627e,gold})[i];
            int x=5+i*17,y=7+(i%2)*4;
            square(x,y+3,15,12,ink);square(x,y,15,12,c);
            rect(x+2,y+1,11,2,px_mix(c,white,145));
            if(i==0){disc(x+7,y+6,3,ink);disc(x+7,y+6,1,c);}
            if(i==1){for(int j=0;j<4;j++)rect(x+7-j,y+4+j,1+2*j,1,ink);}
            if(i==2){rect(x+4,y+4,7,5,ink);rect(x+5,y+5,5,3,c);}
            if(i==3){rect(x+6,y+3,2,7,ink);rect(x+4,y+5,6,2,ink);}
            disc(x+7,y-3,1,i==2?white:c);
        }
        gleam(49,4,3,white);rect(21,3,2,3,mint);rect(20,3,4,1,mint);
        break;
    case 11: /* Pulse Tap */
        skybox(0x151344,0x372684);
        for(int i=0;i<3;i++){
            arc(28,15,6+7*i,0,360,2,i==0?white:i==1?mint:sky);
        }
        disc(28,15,3,pink);
        for(int i=0;i<6;i++)rect(49+i*5,12-i%4*2,2,3+i%4*4,0x49cde4);
        for(int j=0;j<17;j++){
            int w=j<10?j:10-j/2;
            rect(33+j/4,10+j,w+3,1,ink);
            if(j>1)rect(34+j/4,10+j,w,1,white);
        }
        bar(39,20,45,26,4,ink);bar(39,20,45,26,2,white);
        break;
    case 12: /* Reflex Dial */
        skybox(0x2a233e,0x132341);
        for(int j=0;j<6;j++)for(int i=0;i<4;i++)
            rect(56+i*5,j*5,5,5,(i+j)%2?white:ink);
        for(int i=0;i<12;i++){
            int c=i<5?mint:i<9?gold:crimson;
            arc(27,25,21,181+i*15,191+i*15,4,c);
        }
        bar(26,25,43,9,5,ink);bar(26,25,43,9,3,crimson);
        disc(27,25,6,ink);disc(27,25,4,cream);rect(5,24,44,3,ink);
        break;
    case 13: /* Traffic Roundabout */
        rect(0,0,76,27,0x75b962);
        rect(0,7,76,13,0x3c405d);
        for(int i=0;i<10;i++)rect(i*8,13,4,1,white);
        disc(38,13,17,0xe6e1ba);disc(38,13,15,0x3c405d);
        disc(38,13,8,cream);disc(38,13,7,0x409555);
        disc(36,11,4,0x92ce49);disc(41,15,3,lime);
        for(int i=0;i<2;i++){
            int x=i?52:5,y=i?12:5;
            square(x,y,19,10,ink);square(x+1,y+1,17,8,i?gold:crimson);
            rect(x+4,y+2,10,6,0x142a43);rect(x+6,y+2,6,6,i?gold:crimson);
            rect(x+5,y+2,8,1,sky);rect(x+16,y+2,2,2,white);
        }
        break;
    case 14: /* Drop & Catch */
        skybox(0x4ab7f7,0xfef1a8);
        px_oval(p,12,7,11,3,cream);disc(15,5,4,cream);
        px_oval(p,67,9,13,4,cream);
        for(int i=0;i<6;i++)disc(15*i,29,10+i%3*3,0x57af53);
        for(int j=0;j<10;j++){
            int x=26+j/3;
            rect(x,16+j,25-2*(j/3),1,0x642b2a);
            if(j<8)rect(x+2,16+j,21-2*(j/3),1,j%3?0xffa844:0x9b4422);
        }
        rect(24,14,29,4,ink);rect(25,15,27,2,gold);
        disc(36,8,5,crimson);disc(41,8,5,crimson);
        rect(38,1,2,5,ink);rect(40,1,6,3,0x229749);rect(33,6,3,2,cream);
        break;
    case 15: /* HeartBeat */
        rect(0,0,76,27,0x0b2539);
        for(int j=0;j<27;j+=6)rect(0,j,76,1,0x1e4253);
        for(int i=0;i<76;i+=6)rect(i,0,1,27,0x1e4253);
        for(int i=0;i<2;i++){
            int x=2+46*i;
            bar(x,15,x+5,15,2,mint);bar(x+5,15,x+10,5,2,mint);
            bar(x+10,5,x+15,22,2,mint);bar(x+15,22,x+18,11,2,mint);
            bar(x+18,11,x+20,15,2,mint);rect(x+20,14,9,2,mint);
        }
        for(int i=-1;i<=1;i+=2)disc(38+i*6,9,7,crimson);
        for(int j=0;j<14;j++)rect(25+j,11+j,27-2*j,1,j>9?0xa51246:crimson);
        rect(28,6,4,4,0xffacb7);rect(30,4,5,2,0xffacb7);
        rect(36,9,4,11,cream);rect(32,13,12,3,cream);
        break;
    case 16: /* Laser Gate */
        skybox(0x271751,0x713594);
        for(int i=0;i<8;i++)rect(i*11,14-i*11%9,8,20,0x321f59);
        rect(0,23,76,4,ink);rect(0,23,76,1,sky);
        rect(0,17,76,5,crimson);rect(0,19,76,1,white);
        for(int x=5;x<70;x+=61){
            rect(x,3,5,20,ink);rect(x+1,3,2,19,0x574b91);
            rect(x-2,15,9,8,ink);rect(x,17,5,4,pink);
        }
        square(34,1,13,9,cream);rect(38,3,10,5,ink);rect(42,4,5,2,sky);
        rect(34,9,9,5,0x58abff);bar(34,11,29,15,3,cream);bar(42,13,48,11,3,cream);
        bar(35,9,22,5,3,gold);gleam(52,6,2,pink);
        break;
    case 17: /* Color Slice */
        for(int y=0;y<27;y++){
            rect(0,y,46-y/2,1,0xbb2348);rect(46-y/2,y,40+y/2,1,0x1944b7);
        }
        for(int i=0;i<4;i++){
            rect(i*6,4+i*6,10,2,0xff796b);rect(64-i*5,4+i*6,12,2,sky);
        }
        for(int j=0;j<23;j++){
            int w=j<11?13:24-j;
            rect(38-w,j+2,1+2*w,1,ink);
            if(j>1 && w>=3){
                rect(40-w,j+2,w-2,1,0xff485c);rect(38,j+2,w-1,1,sky);
            }
        }
        bar(42,3,35,13,3,cream);rect(34,11,9,3,cream);bar(41,13,35,21,3,cream);
        break;
    case 18: /* StopWatch Duel */
        skybox(0x202449,0x5d4160);
        for(int x=0;x<76;x+=6)rect(x,19-x%8,3,15,0x332139);
        square(8,3,60,22,ink);square(10,4,56,19,0x9c93bb);
        square(13,6,50,15,0x172334);
        rect(18,1,9,3,crimson);rect(48,1,9,3,mint);
        digit(17,9,0,2,mint);digit(26,9,3,2,mint);
        rect(35,16,3,3,cream);digit(41,9,0,2,gold);digit(51,9,0,2,gold);
        break;
    case 19: /* Meteor Hop */
        skybox(0x231359,0x9e419e);cover_stars(p,431);
        disc(9,28,14,0x9972dd);disc(9,30,13,0x4f348c);disc(14,22,3,0x352467);
        disc(65,23,12,0xff9245);disc(65,26,11,0xd44752);disc(59,19,3,0x9e3150);
        for(int i=0;i<11;i++)disc(17+4*i,4+(i-5)*(i-5)/2,1,gold);
        bar(39,8,30,16,5,crimson);bar(38,9,33,13,3,gold);
        cover_gem(p,41,7,6,0xd64b40,orange);gleam(43,5,2,cream);
        break;
    case 20: /* Pipe Wheel */
        rect(0,0,76,27,0x243758);
        for(int i=0;i<5;i++)for(int j=0;j<7;j++)rect(j*14-7*(i%2),6*i,13,5,0x375273);
        for(int k=0;k<4;k++){
            int c=((int[]){ink,0x00867c,0x27dbad,0xb5ffdb})[k];
            int w=((int[]){13,11,8,2})[k];
            int e=k==3?-3:0;
            bar(0,13+e,63+e,13+e,w,c);
            bar(62+e,13+e,62+e,20,w,c);
        }
        for(int i=0;i<3;i++){rect(6+22*i,6,6,15,ink);rect(7+22*i,7,3,13,mint);}
        disc(29,13,12,ink);arc(29,13,9,0,360,4,crimson);
        for(int i=-1;i<=1;i+=2)bar(22,13+7*i,36,13-7*i,3,crimson);
        disc(29,13,3,ink);disc(29,13,2,gold);
        rect(55,18,15,4,ink);rect(56,19,13,2,mint);rect(58,22,9,5,sky);
        rect(60,22,2,4,white);
        break;
    case 21: /* Safe Cracker */
        rect(0,0,76,27,0x2a2336);
        for(int i=0;i<12;i++){
            int x=i*7;
            rect(x,18-i*7%11,6,20,0xcd6b26);
            rect(x,17-i*7%11,6,2,gold);
        }
        square(17,0,41,27,ink);square(19,1,37,24,0x8391aa);
        square(22,3,31,20,0x303955);
        for(int y=4;y<22;y+=13)rect(17,y,6,6,0xc3cfe0);
        disc(39,13,9,ink);disc(39,13,7,gold);disc(39,13,5,0x85451d);
        disc(39,12,3,ink);rect(38,13,3,4,ink);gleam(46,6,2,white);
        break;
    case 22: /* Fusion 3x3 */
        skybox(0x542084,0xfd8b52);
        for(int i=0;i<3;i++){
            int x=5+23*i,y=6-2*i;
            square(x,y+2,20,18,ink);
            square(x,y,20,18,i==0?sky:i==1?mint:gold);
            rect(x+2,y,16,2,cream);
            digit(x+6,y+4,2<<i,2,ink);
        }
        gleam(49,4,2,white);gleam(70,20,2,white);
        break;
    case 23: /* Minesweeper Ring */
        for(int j=0;j<3;j++)for(int i=0;i<9;i++)
            rect(i*9,j*9,9,9,(i+j)%2?0x61ac53:0x91ce4e);
        rect(15,4,3,19,ink);
        for(int i=0;i<13;i++)rect(17+i,4+i/3,1,10-i*2/3,crimson);
        rect(10,22,13,3,ink);
        for(int j=0;j<4;j++){
            float a=j*.785398f;
            int x=cosf(a)*13,y=sinf(a)*13;
            bar(50-x,13-y,50+x,13+y,3,ink);
        }
        disc(50,13,10,ink);disc(49,12,8,0x413b60);disc(51,14,6,ink);
        rect(44,8,5,3,white);disc(52,15,3,crimson);disc(52,15,1,gold);
        break;
    case 24: /* Lights Out Dial */
        skybox(0x0d1135,0x6a367a);
        for(int j=0;j<5;j++){
            int x=8+j*15,h=j%2?7:13;
            int on=j==2;
            if(on)disc(x,h,14,0xb75940);
            rect(x-1,0,2,h,ink);rect(x-3,h-6,6,4,0x8586af);
            disc(x,h+2,on?9:5,ink);disc(x,h+2,on?8:4,on?gold:0x686088);
            if(on){
                disc(x,h+2,5,cream);
                for(int s=-1;s<=1;s+=2)bar(x,h,x+3*s,h+4,1,orange);
            }else rect(x-2,h,2,2,0xbcafcb);
        }
        gleam(26,17,2,cream);gleam(50,19,2,gold);
        break;
    case 25: /* Pet Orb */
        skybox(0xff9cae,0xffdb9b);
        px_oval(p,12,13,16,4,cream);disc(9,10,5,cream);
        for(int x=0;x<90;x+=12)disc(x,30,10+x%5,0x70ba6a);
        cover_cat(p,34,13,mint,1);
        for(int i=0;i<2;i++){
            int x=54+10*i,y=8+5*i;
            disc(x-2,y,2,crimson);disc(x+2,y,2,crimson);
            for(int j=0;j<5;j++)rect(x-4+j,y+j,9-2*j,1,crimson);
            rect(x-3,y-1,2,1,white);
        }
        break;
    case 26: /* Step Dungeon */
        rect(0,0,76,27,0x18152b);
        for(int j=0;j<5;j++)for(int i=0;i<8;i++)
            rect(i*11-5*(j%2),6*j,10,5,(i+j)%3?0x3c3157:0x504572);
        disc(38,15,14,ink);rect(24,14,29,14,ink);
        for(int s=-1;s<=1;s+=2){
            int x=38+23*s;
            rect(x-1,13,3,10,0x6e3328);
            for(int i=0;i<9;i++)rect(x-i/2,4+i,i+1,1,orange);
            disc(x,13,4,orange);disc(x,13,2,gold);rect(x-4,17,9,2,ink);
        }
        for(int j=0;j<13;j++)rect(39-j,2+j,2*j+1,1,j<9?0x9b79fa:0x6743c8);
        rect(27,12,24,2,gold);rect(24,14,30,2,lilac);
        rect(34,17,3,4,cream);rect(42,17,3,4,cream);
        rect(30,23,18,4,0x6543b5);rect(36,23,6,3,gold);
        break;
    case 27: /* Zen Garden */
        skybox(0xff9c84,0xffefb5);disc(50,10,8,0xff5746);
        hills(22,28,0x8e7191);hills(24,23,0x506075);
        rect(0,17,76,10,0xf5cd89);
        for(int j=0;j<3;j++)rect(0,19+j*3,76,1,0xd69261);
        for(int j=0;j<3;j++){
            px_oval(p,30,21,21-5*j,5-j,0xc89053);
            px_oval(p,30,21,20-5*j,4-j,0xffdd9b);
        }
        px_oval(p,27,17,8,5,0x423e5b);px_oval(p,25,15,5,3,0x838690);
        px_oval(p,37,20,6,3,0x60627b);
        for(int j=0;j<3;j++){
            int x=5+j*5;
            rect(x,0,3,27,0x24604b);
            for(int y=j;y<27;y+=7)rect(x-1,y,5,1,0x8ba84d);
        }
        bar(74,0,57,20,3,0x6f3925);rect(48,17,17,3,0x743c26);
        for(int i=0;i<5;i++)rect(49+i*3,20,2,4,0x743c26);
        break;
    case 28: /* Pico Dice */
        skybox(0x194336,0x3a9881);
        for(int j=0;j<2;j++){
            int x=j?41:15,y=j?6:2;
            int c=j?white:crimson;
            square(x-1,y,23,21,ink);square(x,y,21,20,j?0xb63446:0xb9acd0);
            square(x,y,21,17,j?crimson:white);
            for(int i=-1;i<=1;i++){
                for(int s=-1;s<=1;s+=2)
                    if(i || j)disc(x+10+5*s,y+8+5*i,2,c);
            }
            if(!j)disc(x+10,y+8,2,c);
        }
        gleam(7,15,2,gold);gleam(68,6,3,cream);
        break;
    case 29: /* Idle Reactor */
        skybox(0x131638,0x11608a);
        for(int s=-1;s<=1;s+=2){
            int x=38+30*s;
            rect(x-3,0,7,27,0x273150);rect(x-2,0,2,27,0x597698);
            for(int j=0;j<3;j++)rect(x-4,4+j*9,9,2,sky);
            bar(x,12,x-15*s,12,7,ink);bar(x,12,x-15*s,12,3,sky);
            rect(38+14*s-2,0,5,27,0x18446c);rect(38+14*s,0,2,27,mint);
        }
        disc(38,13,11,0x025ac1);disc(38,13,9,sky);disc(38,13,8,ink);
        for(int s=-1;s<=1;s+=2)for(int j=0;j<8;j++){
            int left=j-4,right=2+j/3;
            rect(38+(s==1?left:-right),13-s*j,right-left+1,1,gold);
        }
        for(int j=0;j<2;j++){
            rect(20,j*23,36,4,ink);
            for(int i=0;i<6;i++)bar(21+i*6,j*23+3,24+i*6,j*23,2,gold);
        }
        break;
    }
}
