/* Pixel illustrations for 76 x 27 RGB565 package covers. Exported on the host. */
#pragma once
static const uint32_t ink=0x171329, ivory=0xfff8df, ice=0x88faff, gold=0xffcc48;
static void slab(brush_t p,int x,int y,int w,int h,uint32_t c)
{
    px_box(p,x+2,y,w-4,h,c);
    px_box(p,x+1,y+1,w-2,h-2,c);
    px_box(p,x,y+2,w,h-4,c);
}
static void song(brush_t p,int x,int y,uint32_t c)
{
    px_box(p,x,y,2,7,c);
    px_box(p,x+2,y+1,2,2,c);
    px_oval(p,x-1,y+6,2,1,c);
}
static void tool_cover(brush_t p,int i)
{
    static const uint32_t bg[][3]={
        {0x251653,0xab4b79,0xffcb76},{0x0b2056,0x1261ad,0x48fbfb},
        {0x51225b,0xbc405f,0xffd568},{0x35184a,0x7549cc,0xff9adc},
        {0x0a3344,0x188774,0xc0fa86},{0x251862,0x455bb0,0x91fcca},
        {0x291561,0xa63088,0x84f5fe},{0x0b3247,0x1b7194,0x86fff2}};
    uint32_t accent=bg[i][2];
    cover_sky(p,bg[i][0],bg[i][1]);
    for(int s=-1;s<=1;s+=2){
        for(int x=0;x<26;x++){
            int h=2+((x*13+3*i)%9);
            px_box(p,38+s*(12+x),27-h,1,h,px_mix(bg[i][0],bg[i][1],75));
        }
        px_star(p,38+s*29,s<0?6:9,2,accent);
        px_star(p,38+s*18,s<0?15:4,1,ivory);
        px_star(p,38+s*33,17,0,ivory);
        px_star(p,38+s*23,10,0,ice);
    }
    px_oval(p,38,24,16,2,ink);
    if(i==0){ /* Two mirrored glass flasks and a trickle of sand. */
        for(int s=-1;s<=1;s+=2){
            for(int y=0;y<9;y++){
                int r=y<6?y+2:8;
                px_box(p,38-r,13+y*s,2*r+1,1,ink);
                px_box(p,40-r,13+y*s,2*r-3,1,0x8fe7fe);
                if(y>1)px_box(p,41-r,13+y*s,2*r-5,1,0x395385);
                if(y>=3)px_box(p,39-r,13+y*s,1,1,ivory);
            }
            slab(p,27,11+s*10,23,5,ink);
            px_box(p,29,12+s*10,19,3,0xe37525);
            px_box(p,29,12+s*10,19,1,gold);
            px_box(p,30,12+s*10,4,1,ivory);
        }
        for(int y=0;y<5;y++){
            px_box(p,38-y,12-y,1+2*y,1,y==4?ivory:gold);
            px_box(p,38-y,18+y/2,1+2*y,1,gold);
        }
        px_box(p,38,13,1,3,gold);px_box(p,38,17,1,1,ivory);
    }else if(i==1){
        for(int y=0;y<3;y++)px_box(p,13+y*3,11+y*4,17-y*3,1,ice);
        px_box(p,35,0,8,6,ink);px_box(p,36,1,6,2,ivory);
        px_line(p,46,6,48,8,4,ink);px_line(p,46,5,48,7,2,0xff6655);
        px_dot(p,39,14,11,ink);px_dot(p,39,14,9,0x249bc5);
        px_dot(p,39,13,8,ice);px_dot(p,39,13,7,ivory);
        for(int a=0;a<8;a++)px_box(p,39+roundf(6*cosf(.7854f*a)),13+roundf(6*sinf(.7854f*a)),1,1,ink);
        px_line(p,39,13,39,8,2,ink);px_line(p,39,13,44,10,2,0xff4758);
        px_dot(p,39,13,1,ink);
    }else if(i==2){
        for(int x=0;x<12;x++){
            int h=x<5?5:x+1;
            px_box(p,27+x,13-h,2,h*2+1,ink);
            if(x>0)px_box(p,27+x,15-h,1,2*h-3,x<5?0xf78a29:gold);
        }
        px_box(p,38,2,2,23,ink);px_box(p,36,5,1,16,ivory);
        px_box(p,28,10,4,2,ivory);
        for(int n=0;n<3;n++)for(int s=-1;s<=1;s+=2)
            px_line(p,43+n*5,13+s*(3+n*2),45+n*5,13,2,n?accent:ivory);
        song(p,19,7,ivory);
    }else if(i==3){
        for(int s=-1;s<=1;s+=2)for(int j=0;j<7;j++){
            int r=(int[]){2,4,7,3,5,2,1}[j];
            px_box(p,37+s*(13+j*3),13-r,2,1+2*r,j%2?ice:accent);
        }
        px_box(p,36,18,5,6,ink);px_box(p,38,19,1,4,ice);
        slab(p,30,22,17,4,ink);px_box(p,32,23,13,1,ice);
        for(int j=0;j<2;j++){
            uint32_t c=j?ice:ink;
            px_box(p,29+j,11,19-j*2,7-j,c);slab(p,30+j,15,17-2*j,6-2*j,c);
        }
        slab(p,31,1,15,17,ink);slab(p,33,2,11,14,0xd64493);
        slab(p,33,2,10,12,accent);px_box(p,35,3,5,2,ivory);
        for(int j=0;j<3;j++)for(int s=-1;s<=1;s+=2)px_box(p,37+4*s,6+j*3,3,1,ink);
    }else if(i==4){
        px_oval(p,38,15,13,10,ink);px_oval(p,38,15,11,9,0xbb2446);
        px_oval(p,38,14,11,8,0xff4b4d);px_oval(p,35,12,7,5,0xff6854);
        px_box(p,30,11,2,3,ivory);px_box(p,32,10,2,1,ivory);
        cover_eyes(p,39,16,4);
        for(int s=-1;s<=1;s+=2){
            px_line(p,38,7,38+6*s,4,5,ink);px_line(p,38,7,38+6*s,4,3,0x49c566);
            px_line(p,38,7,38+4*s,9,2,accent);
        }
        px_line(p,38,7,39,2,3,0x52ec63);
        px_line(p,38,6,39,2,1,accent);
    }else if(i==5){
        slab(p,33,1,11,6,ink);px_box(p,35,2,7,2,gold);
        slab(p,21,5,35,19,ink);slab(p,23,7,31,15,0x3573ad);
        px_box(p,24,7,29,2,ice);slab(p,24,9,29,12,ink);
        const int nums[3]={0x7b6f,0x73e7,0x5bc9};
        for(int k=0;k<3;k++){
            if(k)px_box(p,23+k*10,10,1,10,0x526581);
            for(int j=0;j<15;j++)if(nums[k]&(1<<(14-j)))px_box(p,26+k*10+(j%3)*2,10+j/3*2,2,2,k==2?gold:accent);
        }
        px_star(p,62,14,3,ivory);px_box(p,12,14,6,2,accent);
    }else if(i==6){
        for(int j=0;j<2;j++){
            uint32_t c=j?ice:ink;
            for(int n=0;n<2;n++){
                int x=32+14*n,y=19-3*n;
                px_oval(p,x,y,6-j*2,5-j*2,j?(n?gold:ice):ink);
                px_box(p,x+1+j,y-14,6-j*3,15,c);
            }
            px_line(p,36,7,49,4,7-j*3,c);
        }
        px_box(p,30,17,3,1,ivory);px_box(p,44,14,3,1,ivory);
        song(p,18,7,gold);song(p,59,12,ivory);
    }else{
        slab(p,26,3,25,21,ink);slab(p,28,5,21,17,0x267bad);
        for(int s=-1;s<=1;s+=2){
            px_line(p,38+7*s,13,38+4*s,10,2,ice);
            px_line(p,38+7*s,13,38+4*s,16,2,ice);
        }
        px_line(p,37,18,40,8,2,ivory);
    }
}
