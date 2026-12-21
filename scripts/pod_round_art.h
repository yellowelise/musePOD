/* Shared, resolution-independent angular coordinates for the menu and boards. */
static pod_pen_t polar_at(pod_pen_t p, float angle, float radius)
{
    float a=angle*0.017453293f;
    p.x+=(int)lroundf(sinf(a)*radius);
    p.y-=(int)lroundf(cosf(a)*radius);
    return p;
}

static void radial_line(pod_pen_t a, pod_pen_t b, int width, uint32_t color)
{
    stroke(a,0,0,b.x-a.x,b.y-a.y,width,color);
}

/* Convert clock bearings to LVGL angles, splitting arcs across three o'clock. */
static void sector(pod_pen_t p, int radius, int width, float bearing, int half, uint32_t color)
{
    int start=(int)round_wrap(bearing+270-half), end=start+half*2;
    art_arc(p,radius,width,start,end>360?360:end,color);
    if (end>360) art_arc(p,radius,width,0,end-360,color);
}

static void round_digit(pod_pen_t p, int n, uint32_t color)
{
    static const char *const labels[]={"0","1","2","3","4","5","6","7","8"};
    lv_draw_label_dsc_t d;
    lv_draw_label_dsc_init(&d);
    d.text=labels[n];
    d.font=&lv_font_montserrat_20;
    d.color=lv_color_hex(color);
    d.align=LV_TEXT_ALIGN_CENTER;
    lv_area_t box={p.x-15,p.y-12,p.x+15,p.y+13};
    lv_draw_label(p.layer,&d,&box);
}

static void round_arrow(lv_event_t *e)
{
    pod_pen_t p=art_at(e);
    int direction=(int)(intptr_t)lv_event_get_user_data(e);
    for (int i=-1;i<=1;i+=2) stroke(p,-5*direction,11*i,6*direction,0,5,deck_mint);
}

static void round_icon(lv_event_t *e)
{
    enum deck_page kind=(enum deck_page)(intptr_t)lv_event_get_user_data(e);
    pod_pen_t p=art_at(e);
    p.y-=12;
    const uint32_t gold=0xffd054, blue=0x75bfff, pink=0xff658c;
    switch (kind) {
    case POD_ORBIT:
        art_arc(p,21,3,0,360,0x596a97);
        sector(p,23,7,53,32,deck_mint);
        disc(p,-14,14,6,0xffffff);
        art_star(p,12,gold);
        break;
    case POD_SHIELD:
        wedge(p,-20,-16,20,-16,0,23,deck_mint);
        art_box(p,0,-6,38,21,9,deck_mint);
        wedge(p,-13,-11,13,-11,0,14,0x155774);
        spark(p,0,-4,9,0xffffff);
        break;
    case POD_BOUNCE:
        sector(p,24,7,210,47,pink);
        stroke(p,-4,13,13,-10,3,0x657dac);
        disc(p,13,-10,10,blue);
        disc(p,10,-13,3,0xffffff);
        break;
    case POD_LANES:
        art_arc(p,22,3,0,360,blue);
        art_arc(p,13,3,0,360,0xab9cf7);
        disc(p,-11,3,6,deck_mint);
        art_star(polar_at(p,58,22),9,gold);
        break;
    case POD_PINS:
        for (int i=0;i<5;i++) {
            pod_pen_t pin=polar_at(p,72*i,19);
            radial_line(p,pin,3,0x9ca8d0);
            disc(pin,0,0,5,i%2?pink:gold);
        }
        disc(p,0,0,10,0x9796ff);
        break;
    case POD_RINGS:
        for (int i=0;i<3;i++) sector(p,9+7*i,5,170+50*i,146,pads[i]);
        break;
    case POD_KNOTS:
        for (int i=0;i<5;i++)
            radial_line(polar_at(p,i*72,20),polar_at(p,i*72+144,20),3,0xab9cf7);
        for (int i=0;i<5;i++) disc(polar_at(p,i*72,20),0,0,5,deck_colors[i]);
        break;
    case POD_RECALL:
        for (int i=-1;i<=1;i++) {
            pod_pen_t q={p.layer,p.x+i*23,p.y+(i?6:-9)};
            disc(q,0,0,13,deck_colors[i+2]);
            round_digit(q,i+2,deck_ink);
        }
        break;
    case POD_PEGS:
        for (int i=0;i<8;i++) {
            pod_pen_t q=polar_at(p,i*45,19);
            disc(q,0,0,6,i==2 ? 0x57628b : deck_mint);
            if (i!=2) disc(q,-1,-2,2,0xffffff);
        }
        break;
    case POD_SONAR:
        art_arc(p,22,3,0,360,0x55c4a4);
        art_arc(p,13,2,0,360,0x55c4a4);
        sector(p,20,20,25,25,0x21736c);
        stroke(p,0,0,15,-13,3,deck_mint);
        disc(p,-9,7,5,gold);
        break;
    default: break;
    }
}

static void round_action_art(pod_pen_t p, const round_game_t *r)
{
    const uint32_t gold=0xffd054, pink=0xff658c, track=0x354971;
    uint32_t pulse=r->flash<0?pink:r->flash>0?deck_mint:0x465882;
    art_arc(p,132,3,0,360,pulse);
    switch (r->kind) {
    case POD_ORBIT: {
        art_arc(p,110,5,0,360,track);
        sector(p,121,26,r->target,32-2*r->score,0x21a48b);
        sector(p,122,4,r->target,32-2*r->score,deck_mint);
        for (int i=1;i<=5;i++)
            disc(polar_at(p,r->angle+(r->score%2?1:-1)*i*7,108),0,0,8-i,0x8394cb);
        disc(polar_at(p,r->angle,108),0,0,12,0xffffff);
        disc(p,0,0,55,0x253355);
        art_star(p,35,gold);
        break;
    }
    case POD_SHIELD: {
        disc(p,0,0,41,0x243d61);
        disc(p,0,0,30,0x599aeb);
        disc(p,9,8,11,0x4267bc);
        disc(p,-10,-11,7,0x9eeaff);
        sector(p,63,12,r->paddle,38,deck_mint);
        sector(p,126,5,r->paddle,12,deck_mint);
        pod_pen_t rock=polar_at(p,r->target,r->distance);
        radial_line(rock,polar_at(p,r->target,125),4,0xbf4f6c);
        disc(rock,0,0,11,pink);
        disc(rock,-2,-2,6,gold);
        break;
    }
    case POD_BOUNCE: {
        art_arc(p,114,2,0,360,track);
        sector(p,126,12,r->paddle,35,deck_mint);
        if (r->started) {
            for (int i=1;i<=3;i++)
                disc(p,(int)(r->x-r->vx*i*.042f),(int)(r->y-r->vy*i*.042f),7-i,0x4a6d9d);
        } else if (!r->over) {
            for (int i=1;i<=5;i++)
                disc(polar_at(p,round_angle(r->vx,r->vy),20*i),0,0,3,0x8294bb);
        }
        disc(p,(int)r->x,(int)r->y,10,gold);
        disc(p,(int)r->x-3,(int)r->y-3,3,0xffffff);
        break;
    }
    case POD_LANES: {
        art_arc(p,67,6,0,360,0x645493);
        art_arc(p,111,6,0,360,track);
        pod_pen_t goal=polar_at(p,r->target,r->slot[0]?108:64);
        pod_pen_t mine=polar_at(p,r->target,r->slot[0]?64:108);
        art_star(goal,17,gold);
        disc(mine,0,0,14,pink);
        cross_mark(mine,6,4,deck_ink);
        for (int i=0;i<4;i++)
            disc(polar_at(p,r->angle-9*i,r->lane?108:64),0,0,11-i*2,i?0x409490:deck_mint);
        disc(polar_at(p,r->angle,r->lane?108:64),0,0,5,0xffffff);
        break;
    }
    case POD_PINS:
        for (int i=0;i<r->score+2;i++) {
            pod_pen_t q=polar_at(p,r->angle+r->slot[i],87);
            radial_line(p,q,4,0x8394cb);
            disc(q,0,0,11,i<2?pink:deck_mint);
        }
        disc(p,0,0,44,0x7461c8);
        disc(p,0,0,34,0x413b87);
        spark(p,0,0,20,0xffdb77);
        stroke(p,0,120,0,98,4,gold);
        wedge(p,0,95,-8,106,8,106,gold);
        disc(p,0,119,8,gold);
        break;
    default: break;
    }
}

static void sonar_art(pod_pen_t p, const round_game_t *r)
{
    disc(p,0,0,128,0x12323f);
    for (int i=1;i<=4;i++) art_arc(p,32*i,2,0,360,0x256066);
    stroke(p,-126,0,126,0,2,0x256066);
    stroke(p,0,-126,0,126,2,0x256066);
    if (!r->moves) {
        sector(p,125,124,39,22,0x175352);
        radial_line(p,polar_at(p,61,126),3,deck_mint);
        spark(p,0,0,15,deck_mint);
    }
    for (int i=0;i<r->moves;i++) {
        int x=r->probe_x[i], y=r->probe_y[i];
        float radius=hypotf(x-r->x,y-r->y);
        pod_pen_t q={p.layer,p.x+x,p.y+y};
        if (i>=r->moves-2) {
            uint32_t color=i==r->moves-1?deck_mint:0x7787c6;
            for (int j=0;j<360;j+=6) {
                pod_pen_t dot=polar_at(q,j,radius);
                int dx=dot.x-p.x,dy=dot.y-p.y;
                if (dx*dx+dy*dy<127*127) disc(dot,0,0,2,color);
            }
        }
        disc(q,0,0,5,i==r->moves-1?0xffda65:0x91a3de);
    }
    if (r->over) {
        pod_pen_t star={p.layer,p.x+(int)r->x,p.y+(int)r->y};
        art_star(star,18,0xffda65);
    }
}

static void round_art(lv_event_t *e)
{
    pod_pen_t p=art_at(e);
    const round_game_t *r=&deck.round;
    if (r->kind<=POD_PINS) { round_action_art(p,r); return; }
    if (r->kind==POD_SONAR) { sonar_art(p,r); return; }
    if (r->kind==POD_RINGS) {
        for (int i=0;i<3;i++) {
            int radius=55+37*i, a=r->slot[i]*45;
            sector(p,radius,27,a+180,161,pads[i]);
            disc(polar_at(p,a,radius-14),0,0,6,a ? 0x556487 : 0xffffff);
        }
        wedge(p,0,-116,-10,-132,10,-132,0xffffff);
        spark(p,0,0,15,0xffdf74);
        return;
    }
    art_arc(p,105,3,0,360,0x354971);
    if (r->kind==POD_KNOTS) {
        int index[8];
        for (int i=0;i<8;i++) index[r->slot[i]]=i;
        for (int i=0;i<8;i++) {
            int a=index[i],b=index[(i+1)%8];
            bool edge=abs(a-b)==1 || abs(a-b)==7;
            radial_line(polar_at(p,a*45,104),polar_at(p,b*45,104),5,edge?deck_mint:0xab92ff);
        }
    }
    if (r->kind==POD_PEGS) {
        art_arc(p,30,3,0,360,0x465d89);
        sector(p,16,5,60,134,deck_colors[4]);
        wedge(p,-18,-4,-15,6,-6,-3,deck_colors[4]);
    }
    int count=r->kind==POD_PEGS?10:8;
    for (int i=0;i<count;i++) {
        pod_pen_t q=polar_at(p,i*360/count,104);
        int v=r->slot[i];
        if (r->kind==POD_PEGS) {
            int mask=r->history[r->score];
            bool can=r->selection>=0 && peg_jump(mask,r->selection,i);
            disc(q,0,0,23,r->selection==i?0xffda65:can?deck_mint:0x415279);
            disc(q,0,0,18,deck_ink);
            if (mask&(1<<i)) {
                disc(q,0,0,15,0x56cace);
                disc(q,-5,-5,5,0xdbffff);
            } else if (can) spark(q,0,0,12,deck_mint);
        } else if (r->kind==POD_KNOTS) {
            disc(q,0,0,22,r->selection==i?0xffffff:deck_ink);
            disc(q,0,0,17,deck_colors[v%6]);
            spark(q,0,0,13,deck_ink);
        } else {
            bool wrong=i==r->selection && r->flash<0;
            bool visible=!r->score || v<r->score || r->over;
            disc(q,0,0,25,wrong?pads[1]:v<r->score?deck_mint:visible?deck_colors[2]:0x354971);
            if (visible) round_digit(q,v+1,deck_ink);
            else spark(q,0,0,12,0xa7bcec);
        }
    }
    if (r->kind==POD_RECALL && !r->over) round_digit(p,r->score+1,deck_mint);
}
