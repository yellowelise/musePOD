/* Store-only assets, in half-panel coordinates like the adventure sprites. */
static void ring(int radius,int width,unsigned color) {
    for(int y=-radius;y<=radius;y++)for(int x=-radius;x<=radius;x++){
        int r2=x*x+y*y,inner=radius-width;
        if(r2<=radius*radius && r2>inner*inner)canvas[120+y][117+x]=px565(color);
    }
}
static void board(int id) {
    px_box(canvas,0,0,234,234,0x10162b);
    if(id==TRIS){
        for(int i=-1;i<=1;i+=2){
            px_box(canvas,116+22*i,60,3,121,0x465983);
            px_box(canvas,57,119+22*i,121,3,0x465983);
        }
        for(int i=0;i<9;i++)px_dot(canvas,73+i%3*44,76+i/3*44,2,0x394977);
    }
    if(id==ECHO){
        const unsigned colors[]={0x39dfbc,0xff658c,0x809cff,0xffd054};
        const unsigned rims[]={0x129686,0xbe385f,0x5550b6,0xc17a22};
        for(int y=-66;y<=66;y++)for(int x=-66;x<=66;x++){
            int u=abs(x)-2,v=abs(y)-2,r=u*u+v*v,i=(y>0)*2+(x>0);
            if(u>=0 && v>=0 && r>=196 && r<=4096)
                canvas[y+120][x+117]=px565(r>3660?rims[i]:colors[i]);
        }
        px_dot(canvas,117,120,14,0x26314c);
        px_dot(canvas,117,120,12,0x17203d);
    }
    if(id>=POD_ORBIT && id<=POD_PINS)ring(66,2,0x465882);
    if(id==POD_ORBIT){
        ring(55,3,0x354971);
        px_dot(canvas,117,120,27,0x253355);
    }
    if(id==POD_SHIELD){
        px_dot(canvas,117,120,21,0x243d61);
        px_dot(canvas,117,120,15,0x599aeb);
        px_dot(canvas,121,124,5,0x4267bc);
        px_dot(canvas,112,115,3,0x9eeaff);
    }
    if(id==POD_BOUNCE)ring(57,1,0x354971);
    if(id==POD_LANES){ring(33,3,0x645493);ring(55,3,0x354971);}
    if(id>=POD_KNOTS && id<=POD_PEGS)ring(52,2,0x354971);
    if(id==POD_PEGS){
        ring(15,2,0x465d89);
        for(int i=-55;i<231;i++)
            px_dot(canvas,117+7*sin(i*.01745),120-7*cos(i*.01745),1,0x88d2ff);
        for(int i=0;i<5;i++)px_box(canvas,108+i,118+i,6-i,1,0x88d2ff);
    }
    if(id==POD_SONAR){
        px_dot(canvas,117,120,64,0x12323f);
        for(int i=16;i<=64;i+=16)ring(i,1,0x256066);
        px_box(canvas,54,120,127,1,0x256066);
        px_box(canvas,117,57,1,127,0x256066);
    }
}
static void tile(int id,int k){
    const unsigned mint=0x62f5d0,pink=0xff658c;
    if(id==TRIS){
        if(!k)for(int s=-1;s<=1;s+=2)
            for(int i=-10;i<=10;i++)px_dot(canvas,22+i,20+s*i,3,mint);
        else {
            px_dot(canvas,22,20,14,pink);
            px_dot(canvas,22,20,9,0x10162b);
        }
    }
    if(id==LIGHTS){
        unsigned c=k?0xffda56:0x536488,d=k?0xfffcdd:0x293655;
        px_dot(canvas,22,20,19,k?0x453533:0x1c2440);
        px_dot(canvas,22,20,17,k?0x74502e:0x151d35);
        if(k){
            for(int s=-1;s<=1;s+=2){
                px_line(canvas,22+s*12,18,22+s*14,18,2,c);
                px_line(canvas,22+s*9,9,22+s*11,7,2,c);
            }
            px_box(canvas,21,5,2,3,c);
        }
        px_dot(canvas,22,18,8,c);
        px_box(canvas,18,20,9,8,c);
        for(int s=-1;s<=1;s+=2)px_line(canvas,22+s*3,18,22,21,2,d);
        px_box(canvas,21,21,2,5,d);
        px_box(canvas,18,29,8,2,k?0xfff0a3:0x8292ae);
        px_box(canvas,20,32,4,2,k?0xfff0a3:0x8292ae);
    }
    if(id==PAIRS && !k){
        for(int i=0;i<3;i++){
            int r=7-i,w=17-i*2,h=19-i*2;
            unsigned c=i==0?0x252c59:i==1?0x6570bf:0x373c81;
            px_box(canvas,22-w,20-h+r,2*w+1,2*(h-r)+1,c);
            px_box(canvas,22-w+r,20-h,2*(w-r)+1,2*h+1,c);
            for(int a=-1;a<=1;a+=2)for(int b=-1;b<=1;b+=2)px_dot(canvas,22+a*(w-r),20+b*(h-r),r,c);
        }
        for(int i=-8;i<=8;i++){
            int w=12/(abs(i)+1)-1;
            px_box(canvas,21-w,22+i,1+w*2,1,0xb6b8ff);
        }
        px_star(canvas,28,14,4,0xffd670);
        px_dot(canvas,15,11,1,0x91baff);
        px_dot(canvas,29,29,1,0x91baff);
    }
}
