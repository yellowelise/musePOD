/* Lua engine 2. Bounded drawing on a 234 x 234 RGB565 surface. */
#pragma once
/* Intersect a scanline with the half-plane u*x >= v. Divisions in C
 * truncate toward zero, so round the two boundaries in opposite directions. */
static inline void wedge_clip(int *lo,int *hi,int u,int v)
{
    if(!u){
        if(v>0)*hi=*lo-1;
    }else if(u>0){
        int first=(v+(v>0?u-1:0))/u;
        if(first>*lo)*lo=first;
    }else{
        int last=(v+(v>0?-u-1:0))/u;
        if(last<*hi)*hi=last;
    }
}
static inline void wedge_fill(uint16_t *row,int x,int lo,int hi,int hole,uint16_t c)
{
    if(lo < -x)lo=-x;
    if(hi > 233-x)hi=233-x;
    int left=hi < -hole?hi:-hole;
    for(int i=lo;i<=left;i++)row[x+i]=c;
    if(hole==0)hole=1;
    for(int i=lo>hole?lo:hole;i<=hi;i++)row[x+i]=c;
}
static int engine_sector(lua_State *L)
{
    game_draw_t *g=draw_context(L);
    int x=coord(L,1),y=coord(L,2),r=coord(L,3),width=coord(L,4);
    int bearing=(int)(lua_tointeger(L,5)%360),half=coord(L,6);
    if(r<=0 || width<=0 || half<=0)return 0;
    draw_cost(L,(2*r+1)*(2*r+1)+80);
    int inner=width>r?0:r-width+1;
    float a=(bearing-half)*.017453293f,b=(bearing+half)*.017453293f;
    int u=(int)lroundf(8192*cosf(a)),v=(int)lroundf(-8192*sinf(a));
    int s=(int)lroundf(-8192*cosf(b)),t=(int)lroundf(8192*sinf(b));
    uint16_t c=ink(L,7);
    for(int j=-r;j<=r;j++){
        if((unsigned)(y+j)>=234)continue;
        uint16_t *row=g->frame+(y+j)*234;
        int outer=(int)sqrtf(r*r-j*j);
        int hole=inner>abs(j)?(int)sqrtf((inner-1)*(inner-1)-j*j)+1:0;
        if(hole>outer)continue;
        int lo=-outer,hi=outer;
        if(half<180){
            wedge_clip(&lo,&hi,u,v*j);
            if(half>90){
                wedge_fill(row,x,lo,hi,hole,c);
                lo=-outer;hi=outer;
            }
            wedge_clip(&lo,&hi,s,t*j);
        }
        wedge_fill(row,x,lo,hi,hole,c);
    }
    return 0;
}
static int engine_tri(lua_State *L)
{
    int x[3],y[3];
    for(int i=0;i<3;i++){x[i]=coord(L,1+2*i);y[i]=coord(L,2+2*i);}
    uint16_t c=ink(L,7);
    game_draw_t *g=draw_context(L);
    draw_cost(L,1200);
    for(int row=0;row<234;row++){
        int lo=513,hi=-513;
        for(int i=0;i<3;i++){
            int k=(i+1)%3,dy=y[k]-y[i];
            if(!dy || (row-y[i])*(row-y[k])>0)continue;
            int col=x[i]+(row-y[i])*(x[k]-x[i])/dy;
            if(col<lo)lo=col;
            if(col>hi)hi=col;
        }
        if(lo<=hi){
            draw_cost(L,hi-lo+1);
            for(int col=lo;col<=hi;col++)plot(g,col,row,c);
        }
    }
    return 0;
}
static int engine_sprite(lua_State *L)
{
    game_draw_t *g=draw_context(L);
    int x=coord(L,1),y=coord(L,2),k=coord(L,3),s=coord(L,4);
    if(k<0 || k>=8 || s<1 || s>4)return 0;
    draw_cost(L,256*s*s+20);
    const uint16_t *p=g->art+ICON_PX+GAME_PX+k*256;
    for(int j=0;j<16*s;j++)for(int i=0;i<16*s;i++){
        uint16_t c=p[(j/s)*16+i/s];
        if(c)plot(g,x+i-8*s,y+j-8*s,c);
    }
    return 0;
}
static int engine_tint(lua_State *L)
{
    game_draw_t *g=draw_context(L);
    int x=coord(L,1),y=coord(L,2),w=coord(L,3),h=coord(L,4),alpha=coord(L,6);
    if(w<=0 || h<=0 || alpha<1 || alpha>32)return 0;
    draw_cost(L,2*w*h+20);
    uint16_t c=ink(L,5);
    for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++){
        if((unsigned)i>=234 || (unsigned)j>=234)continue;
        uint16_t *p=&g->frame[j*234+i];
        int b=32-alpha;
        *p=((((c&0xf81f)*alpha+(*p&0xf81f)*b)>>5)&0xf81f)|
           ((((c&0x07e0)*alpha+(*p&0x07e0)*b)>>5)&0x07e0);
    }
    return 0;
}
static int engine_text(lua_State *L)
{
    static const char keys[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ+-.:/!?% ";
    static const char *const rows[]={
        "75557","26227","71747","71717","55711","74717","74757","71111","75757","75717",
        "25755","65656","34443","65556","74647","74644","34553","55755","72227","11152",
        "55655","44447","57755","57775","25552","75744","25573","75655","34216","72222",
        "55557","55552","55775","55255","55222","71247","02720","00700","00002","02020",
        "11244","22202","71202","51245","00000"};
    size_t n=0;
    const char *s=lua_tolstring(L,3,&n);
    int scale=coord(L,4);
    if(scale<1 || scale>6 || !s || n>40)return 0;
    int x=coord(L,1)-(int)(4*n)*scale/2,y=coord(L,2)-5*scale/2;
    uint16_t c=ink(L,5);
    draw_cost(L,20+20*n*scale*scale);
    game_draw_t *g=draw_context(L);
    for(size_t k=0;k<n;k++,x+=4*scale){
        const char *ch=s[k]?strchr(keys,s[k]):NULL;
        if(!ch)continue;
        for(int j=0;j<5*scale;j++)for(int i=0;i<3*scale;i++)
            if((rows[ch-keys][j/scale]-'0')&(4>>(i/scale)))plot(g,x+i,y+j,c);
    }
    return 0;
}
static int engine_data(lua_State *L)
{
    game_draw_t *g=draw_context(L);
    lua_Integer i=luaL_checkinteger(L,1);
    if(i<1 || i>16)return luaL_error(L,"invalid slot");
    if(lua_gettop(L)>1){
        int value=luaL_checkinteger(L,2);
        if(g->saved[i-1]!=value){g->saved[i-1]=value;g->dirty=true;}
    }
    lua_pushinteger(L,g->saved[i-1]);
    return 1;
}
static int engine_sound(lua_State *L)
{
    int note=coord(L,1);
    if(note>=1 && note<=8){
        game_draw_t *g=draw_context(L);
        g->action=7;g->param=note;
    }
    return 0;
}
static void engine_register(lua_State *L)
{
    lua_register(L,"sector",engine_sector);
    lua_register(L,"tri",engine_tri);
    lua_register(L,"sprite",engine_sprite);
    lua_register(L,"tint",engine_tint);
    lua_register(L,"label",engine_text);
    lua_register(L,"slot",engine_data);
    lua_register(L,"sound",engine_sound);
}
