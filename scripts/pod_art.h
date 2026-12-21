/* Lightweight LVGL artwork. Coordinates are relative to the centre of each
 * touch target. No image decoder, extra framebuffer or network assets. */
typedef struct { lv_layer_t *layer; int x, y; } pod_pen_t;

static pod_pen_t art_at(lv_event_t *e)
{
    lv_area_t a;
    lv_obj_get_coords(lv_event_get_target(e), &a);
    return (pod_pen_t){lv_event_get_layer(e), (a.x1+a.x2+1)/2, (a.y1+a.y2+1)/2};
}

static void art_box(pod_pen_t p, int x, int y, int w, int h, int r, uint32_t color)
{
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = lv_color_hex(color);
    d.radius = r;
    int left = p.x+x-w/2, top = p.y+y-h/2;
    lv_area_t a = {left,top,left+w-1,top+h-1};
    lv_draw_rect(p.layer,&d,&a);
}

static void disc(pod_pen_t p, int x, int y, int r, uint32_t color)
{
    art_box(p,x,y,2*r,2*r,r,color);
}

static void stroke(pod_pen_t p, int x, int y, int u, int v, int width, uint32_t color)
{
    lv_draw_line_dsc_t d;
    lv_draw_line_dsc_init(&d);
    d.p1 = (lv_point_precise_t){p.x+x,p.y+y};
    d.p2 = (lv_point_precise_t){p.x+u,p.y+v};
    d.round_start = d.round_end = 1;
    d.width = width;
    d.color = lv_color_hex(color);
    lv_draw_line(p.layer,&d);
}

static void wedge(pod_pen_t p, int x, int y, int u, int v, int a, int b, uint32_t color)
{
    lv_draw_triangle_dsc_t d;
    lv_draw_triangle_dsc_init(&d);
    d.p[0] = (lv_point_precise_t){p.x+x,p.y+y};
    d.p[1] = (lv_point_precise_t){p.x+u,p.y+v};
    d.p[2] = (lv_point_precise_t){p.x+a,p.y+b};
    d.color = lv_color_hex(color);
    lv_draw_triangle(p.layer,&d);
}

static void art_arc(pod_pen_t p, int radius, int width, int from, int to, uint32_t color)
{
    lv_draw_arc_dsc_t d;
    lv_draw_arc_dsc_init(&d);
    d.center = (lv_point_t){p.x,p.y};
    d.radius = radius;
    d.width = width;
    d.start_angle = from;
    d.end_angle = to;
    d.color = lv_color_hex(color);
    lv_draw_arc(p.layer,&d);
}

static void spark(pod_pen_t p, int x, int y, int r, uint32_t color)
{
    wedge(p,x,y-r,x-r/3,y+1,x+r/3,y+1,color);
    wedge(p,x,y+r,x-r/3,y-1,x+r/3,y-1,color);
    wedge(p,x-r,y,x+1,y-r/3,x+1,y+r/3,color);
    wedge(p,x+r,y,x-1,y-r/3,x-1,y+r/3,color);
}

static void bolt(pod_pen_t p, int s, uint32_t color)
{
    wedge(p,6*s,-12*s,-8*s,2*s,2*s,2*s,color);
    wedge(p,-6*s,12*s,8*s,-2*s,-2*s,-2*s,color);
}

static void art_star(pod_pen_t p, int r, uint32_t c)
{
    wedge(p,0,-r,-r*6/11,r/3,r*6/11,r/3,c);
    wedge(p,-r,-r*3/11,r*5/11,-r*3/11,r*7/11,r*9/11,c);
    wedge(p,r,-r*3/11,-r*5/11,-r*3/11,-r*7/11,r*9/11,c);
}

enum art_mark { PLANET, MOON, HEART, FLASH, UFO, STAR };
static void patch_icon(pod_pen_t p, int mark, uint32_t c, uint32_t bg)
{
    switch (mark) {
    case PLANET:
        disc(p,0,0,17,c);
        stroke(p,-22,9,22,-9,10,bg);
        stroke(p,-23,10,23,-10,5,c);
        disc(p,-6,-8,3,bg);
        break;
    case MOON:
        disc(p,0,0,20,c);
        disc(p,8,-7,16,bg);
        spark(p,10,-8,10,c);
        break;
    case HEART:
        disc(p,-9,-6,12,c);
        disc(p,9,-6,12,c);
        wedge(p,-20,-1,20,-1,0,19,c);
        disc(p,-11,-10,3,bg);
        break;
    case FLASH:
        bolt(p,2,c);
        break;
    case UFO:
        disc(p,0,-3,14,c);
        art_box(p,0,2,34,6,3,bg);
        art_box(p,0,7,48,13,7,c);
        for (int i=-1;i<=1;i++) disc(p,i*12,7,3,bg);
        disc(p,-4,-10,3,bg);
        break;
    case STAR:
        art_star(p,22,c);
        break;
    }
}

static void cross_mark(pod_pen_t p, int size, int width, uint32_t c)
{
    stroke(p,-size,-size,size,size,width,c);
    stroke(p,size,-size,-size,size,width,c);
}

static const uint32_t pads[] = {0x39dfbc,0xff658c,0x809cff,0xffd054};
static void echo_wheel(pod_pen_t p, bool small)
{
    const int angles[] = {180,270,90,0};
    const int signs[] = {STAR,HEART,MOON,FLASH};
    const uint32_t rims[] = {0x129686,0xbe385f,0x5550b6,0xc17a22};
    const int gap = small ? 2 : ECHO_GAP;
    for (int i=0;i<4;i++) {
        int sx = i%2 ? 1 : -1, sy = i<2 ? -1 : 1;
        pod_pen_t q = {p.layer,p.x+gap*sx,p.y+gap*sy};
        int angle = angles[i];
        if (small) {
            art_arc(q,20,16,angle,angle+90,pads[i]);
            continue;
        }
        bool active = deck.game.lit == i;
        uint32_t face = active ? 0xffffff : pads[i];
        art_arc(q,ECHO_OUTER,ECHO_OUTER-ECHO_INNER,angle,angle+90,active ? pads[i] : rims[i]);
        art_arc(q,ECHO_OUTER-7,ECHO_OUTER-7-ECHO_INNER,angle,angle+90,face);
        q.x += 55*sx;
        q.y += 55*sy;
        patch_icon(q,signs[i],active ? rims[i] : deck_ink,face);
    }
    if (!small) {
        disc(p,0,0,28,deck_dim);
        disc(p,0,0,25,0x17203d);
    }
}

static void lamp(pod_pen_t p, bool on, bool small)
{
    if (!small) {
        disc(p,0,0,40,on ? 0x453533 : 0x1c2440);
        disc(p,0,0,34,on ? 0x74502e : 0x151d35);
    }
    int r = small ? 13 : 17;
    uint32_t c = on ? 0xffda56 : 0x536488;
    if (on) {
        int n = small ? 18 : 24;
        for (int s=-1;s<=1;s+=2) {
            stroke(p,s*n,-4,s*(n+4),-4,3,c);
            stroke(p,s*(n-5),-n+1,s*(n-2),-n-2,3,c);
        }
        stroke(p,0,-n-2,0,-n-6,3,c);
    }
    disc(p,0,-4,r,c);
    art_box(p,0,8,17,14,4,c);
    stroke(p,-5,-3,0,3,3,on ? 0xfffcdd : 0x293655);
    stroke(p,5,-3,0,3,3,on ? 0xfffcdd : 0x293655);
    stroke(p,0,3,0,12,3,on ? 0xfffcdd : 0x293655);
    art_box(p,0,19,16,4,2,on ? 0xfff0a3 : 0x8292ae);
    if (!small) art_box(p,0,25,10,4,2,on ? 0xfff0a3 : 0x8292ae);
}

static void nav_icon(lv_event_t *e)
{
    pod_pen_t p = art_at(e);
    p.x -= 33;
    if ((intptr_t)lv_event_get_user_data(e)==-1) {
        for (int i=0;i<4;i++) art_box(p,i%2 ? 5 : -5,i<2 ? -5 : 5,8,8,2,deck_mint);
    } else {
        art_arc(p,10,3,200,360,0xb7bdff);
        art_arc(p,10,3,0,150,0xb7bdff);
        wedge(p,-12,1,-13,-10,-3,-5,0xb7bdff);
    }
}

static void menu_icon(lv_event_t *e)
{
    int game = (int)(intptr_t)lv_event_get_user_data(e);
    pod_pen_t p = art_at(e);
    p.y -= 12;
    switch (game) {
    case TRIS:
        p.x -= 15; p.y -= 5;
        cross_mark(p,12,7,deck_mint);
        p.x += 33; p.y += 9;
        art_arc(p,16,7,0,360,pads[1]);
        break;
    case ECHO: echo_wheel(p,true); break;
    case MAZE:
        art_box(p,0,0,56,44,10,0xa494ff);
        art_box(p,0,0,44,32,5,0x1a2446);
        art_box(p,-12,2,6,29,2,0xa494ff);
        art_box(p,7,-4,6,24,2,0xa494ff);
        art_box(p,-5,1,16,6,2,0xa494ff);
        disc(p,-17,-10,5,deck_mint);
        spark(p,16,9,8,0xffdb66);
        break;
    case PAIRS:
        art_box(p,-12,-4,34,40,8,0x8170d4);
        art_box(p,9,1,40,46,9,0x1a2446);
        art_box(p,9,2,34,40,7,0xff7199);
        spark(p,9,2,13,0xfff3dd);
        break;
    case LIGHTS: lamp(p,true,true); break;
    case REACT:
        disc(p,0,0,23,0x6abaff);
        disc(p,0,0,19,0x203561);
        bolt(p,2,0x87edff);
        break;
    default: break;
    }
}

static void puzzle_icon(lv_event_t *e)
{
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    pod_pen_t p = art_at(e);
    const pod_game_t *g = &deck.game;
    int v = g->cells[i];
    if (deck.page == TRIS) {
        if (v == 1) cross_mark(p,21,11,deck_mint);
        else if (v == 2) art_arc(p,29,10,0,360,pads[1]);
        else disc(p,0,0,4,0x394977);
    } else if (deck.page == LIGHTS) {
        lamp(p,v,false);
    } else if (v) {
        if (i==g->first || i==g->second) {
            patch_icon(p,v-1,deck_ink,deck_colors[v-1]);
        } else {
            art_box(p,0,0,58,66,14,0x6570bf);
            art_box(p,0,0,54,62,12,0x373c81);
            spark(p,-3,3,17,0xb6b8ff);
            spark(p,11,-11,7,0xffd670);
            disc(p,-14,-17,2,0x91baff);
            disc(p,13,18,2,0x91baff);
        }
    } else disc(p,0,0,3,0x313957);
}

static void game_art(lv_event_t *e)
{
    pod_pen_t p = art_at(e);
    const pod_game_t *g = &deck.game;
    if (deck.page == ECHO) {
        echo_wheel(p,false);
    } else if (deck.page == MAZE) {
        /* Join wall segments into continuous rails with rounded ends. */
        for (int i=0;i<81;i++) {
            int x = (i%9-4)*28, y = (i/9-4)*28;
            if (i==POD_EXIT) {
                pod_pen_t q = {p.layer,p.x+x,p.y+y};
                disc(q,0,0,17,0x493a36);
                art_star(q,16,0xffda52);
            } else if (!g->cells[i]) {
                int w = i%9<8 && !g->cells[i+1] ? 28 : 0;
                int h = i<72 && !g->cells[i+9] ? 28 : 0;
                if (w || !h) art_box(p,x+w/2,y,16+w,16,8,0x8379ec);
                if (h) art_box(p,x,y+h/2,16,16+h,8,0x8379ec);
            }
        }
    } else if (deck.page == REACT) {
        uint32_t c = g->playing ? deck_mint : g->finished ? pads[1] : deck_colors[1];
        disc(p,0,0,124,0x273150);
        disc(p,0,0,115,deck_ink);
        for (int i=0;i<8;i++) art_arc(p,122,6,45*i+3,45*i+42,c);
        disc(p,0,0,103,c);
        disc(p,0,0,95,0x17223f);
        p.y -= 16;
        if (g->finished && !g->playing) cross_mark(p,24,12,c);
        else if (g->finished) {
            stroke(p,-32,0,-10,21,12,c);
            stroke(p,-10,21,31,-22,12,c);
        } else bolt(p,4,c);
    }
}

static void marble(lv_event_t *e)
{
    pod_pen_t p = art_at(e);
    disc(p,0,0,13,0x0c827b);
    disc(p,0,-1,11,deck_mint);
    disc(p,-4,-5,3,0xffffff);
}
