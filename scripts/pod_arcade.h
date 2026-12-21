/* Native offline launcher shared by the SDL and ESP32 displays. Only the LVGL
 * thread touches these objects. Buttons queue transitions until after release. */
#include "pod_sprites.h"
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#include "capabilities_registry.h"
#include "esp_random.h"
extern bool pod_voice_toggle(void);
extern const char *pod_voice_name(void);
extern void pod_local_active(bool active);
static const capability_t *deck_accel;
#else
#include <time.h>
#endif

static struct {
    lv_obj_t *root, *note, *cells[12], *time, *ball, *title;
    enum deck_page page, pending;
    bool change, direct_tools;
    pod_game_t game;
    round_game_t round;
    adventure_t adventure;
    landscape_t *layers;
    lv_image_dsc_t scene;
    lv_obj_t *picture;
    unsigned medals;
    int menu;
    uint32_t started, elapsed, goal, last, step_at;
    bool running;
    int previous;
} deck;
static const uint32_t deck_ink = 0x10162b, deck_dim = 0x26314c, deck_mint = 0x62f5d0;
static const uint32_t deck_colors[] = {0x61e8cd,0xffb478,0xc0adff,0xff8ba7,0x88d2ff,0xf7df77};
static const char *const deck_titles[] = {
    "", "POD Arcade", "Tris", "Eco", "Labirinto", "Coppie", "Luci", "Riflessi",
    "Strumenti", "Timer", "Cronometro", "Volume", "Voce",
    "Orbita", "Scudo", "Rimbalzo", "Corsie", "Spilli",
    "Anelli", "Nodi", "Memoria", "Solitario", "Sonar",
    "Bosco", "Laguna", "Cosmo", "Lucciole", "Slalom", "Totem"
};
#include "pod_art.h"
#include "pod_round_art.h"

static uint32_t deck_now(void)
{
#ifdef ESP_PLATFORM
    return (uint32_t)(esp_timer_get_time()/1000);
#else
    struct timespec t;
    timespec_get(&t, TIME_UTC);
    return (uint32_t)((uint64_t)t.tv_sec*1000 + t.tv_nsec/1000000);
#endif
}

static void deck_go(enum deck_page page)
{
    deck.pending = page;
    deck.change = true;
}

static void deck_color(lv_obj_t *obj, uint32_t color)
{
    lv_obj_set_style_bg_color(obj, lv_color_hex(color), 0);
    lv_obj_t *label = lv_obj_get_child(obj, 0);
    if (label) lv_obj_set_style_text_color(label, lv_color_hex(color == deck_dim || color == deck_ink ? 0xf2f5ff : deck_ink), 0);
}

static lv_obj_t *deck_text(lv_obj_t *parent, int x, int y, const char *text, const lv_font_t *font, uint32_t color)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
    lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(obj, text);
    lv_obj_align(obj, LV_ALIGN_CENTER, x, y);
    return obj;
}

static lv_obj_t *deck_box(int x, int y, int w, int h, int r, uint32_t color)
{
    lv_obj_t *obj = lv_obj_create(deck.root);
    lv_obj_remove_style_all(obj);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(obj, w, h);
    lv_obj_align(obj, LV_ALIGN_CENTER, x, y);
    lv_obj_set_style_radius(obj, r, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    deck_color(obj, color);
    return obj;
}

static void deck_click(lv_event_t *event);
static lv_obj_t *deck_target(int x, int y, int w, int h, int action, lv_event_cb_t draw)
{
    lv_obj_t *obj = deck_box(x,y,w,h,18,deck_ink);
    lv_obj_set_style_bg_opa(obj,LV_OPA_TRANSP,0);
    if (draw==puzzle_icon) {
        lv_obj_set_style_bg_opa(obj,LV_OPA_60,LV_STATE_PRESSED);
        lv_obj_set_style_bg_color(obj,lv_color_hex(0x374268),LV_STATE_PRESSED);
    }
    lv_obj_add_flag(obj,LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(obj,draw,LV_EVENT_DRAW_MAIN,(void *)(intptr_t)action);
    lv_obj_add_event_cb(obj,deck_click,LV_EVENT_SHORT_CLICKED,(void *)(intptr_t)action);
    return obj;
}

static lv_obj_t *deck_button(int x, int y, int w, int h, int action, const char *title, uint32_t color)
{
    lv_obj_t *obj = deck_box(x,y,w,h, h > 70 ? 24 : 18, color);
    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0x6379ae), LV_STATE_PRESSED);
    deck_text(obj, 0, 0, title, h >= 79 ? &lv_font_montserrat_28 : &lv_font_montserrat_20, 0xffffff);
    deck_color(obj, color);
    lv_obj_add_event_cb(obj, deck_click, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)action);
    return obj;
}

static void deck_label(int i, const char *txt, uint32_t color)
{
    lv_label_set_text(lv_obj_get_child(deck.cells[i],0), txt);
    deck_color(deck.cells[i], color);
}

static void deck_board(void)
{
    pod_game_t *g = &deck.game;
    for (int i=0; i<(deck.page==PAIRS ? 12 : 9); ++i) lv_obj_invalidate(deck.cells[i]);
    if (deck.page == TRIS) {
        int end = tris_result(g->cells);
        g->finished = end != 0;
        lv_label_set_text(deck.note, end==1 ? "Hai vinto!" : end==2 ? "Vince il POD" : end ? "Pareggio" : "Tu sei X");
    } else if (deck.page == LIGHTS) {
        g->finished = !lights_left(g);
        lv_label_set_text_fmt(deck.note,g->finished ? "Risolto in %d mosse" : "Spegni la griglia  /  %d",g->moves);
    } else if (deck.page == PAIRS) {
        for (int i=0; i<12; i++) {
            int v = g->cells[i];
            bool open = i==g->first || i==g->second;
            deck_color(deck.cells[i],open ? deck_colors[v-1] : 0x252c59);
            lv_obj_set_style_bg_opa(deck.cells[i],v ? LV_OPA_COVER : LV_OPA_TRANSP,0);
        }
        lv_label_set_text_fmt(deck.note,g->finished ? "Completato in %d" : "Trova le coppie  /  %d",g->moves);
    }
}

static void deck_echo(uint32_t now)
{
    pod_game_t *g = &deck.game;
    g->playing = true;
    g->pos = 0;
    g->next = now+500;
    lv_label_set_text_fmt(deck.time,"%d",g->round);
    lv_label_set_text_fmt(deck.note,"Osserva  /  %d di 24",g->round);
}

static void deck_react(const char *text, uint32_t color)
{
    lv_label_set_text(deck.time,text);
    lv_obj_set_style_text_color(deck.time,lv_color_hex(color),0);
    lv_obj_invalidate(deck.cells[0]);
}

static void deck_clock(uint32_t now)
{
    uint32_t ms = deck.elapsed + (deck.running ? now - deck.started : 0);
    if (deck.page == COUNTDOWN) {
        if (deck.running && ms >= deck.goal) {
            deck.elapsed = deck.goal;
            deck.running = false;
            lv_label_set_text(deck.note, "Tempo scaduto!");
            deck_label(0, "Ripeti", deck_colors[5]);
#ifdef ESP_PLATFORM
            if (muse_settings_speaker_on()) muse_voice_request_chirp();
#endif
        }
        ms = ms >= deck.goal ? 0 : deck.goal - ms;
    }
    int tenth = (int)(ms/100);
    if (deck.previous == tenth) return;
    deck.previous = tenth;
    lv_label_set_text_fmt(deck.time,"%02d:%02d.%d",tenth/600,tenth/10%60,tenth%10);
}

static void deck_maze_step(float dx, float dy)
{
    pod_game_t *g = &deck.game;
    if (!maze_move(g,dx,dy)) return;
    lv_obj_align(deck.ball,LV_ALIGN_CENTER,(g->pos%9-4)*28,(g->pos/9-4)*28+15);
    if (g->finished) lv_label_set_text_fmt(deck.note, "Arrivo in %d passi!", g->moves);
    muse_state_poke();
}

static void deck_round_status(void)
{
    const round_game_t *r=&deck.round;
    const char *hint="";
    const char *name=deck_titles[r->kind];
    if (r->kind<=POD_PINS || r->kind==POD_RECALL)
        lv_label_set_text_fmt(deck.title,"%s   %d/%d",name,r->score,r->goal);
    else if (r->kind==POD_PEGS)
        lv_label_set_text_fmt(deck.title,"%s   %d",name,r->goal+1-r->score);
    else if (r->kind==POD_SONAR)
        lv_label_set_text_fmt(deck.title,"%s   %d/8",name,r->moves);
    else lv_label_set_text_fmt(deck.title,"%s   %d",name,r->moves);
    switch (r->kind) {
    case POD_ORBIT: hint="Tocca nel settore verde"; break;
    case POD_SHIELD: hint=r->started?"Blocca le meteore":"Tocca il bordo per difenderti"; break;
    case POD_BOUNCE: hint=r->started?"Segui la palla sul bordo":"Tocca il bordo per servire"; break;
    case POD_LANES: hint=r->started?"Cambia pista per le stelle":"Tocca per partire"; break;
    case POD_PINS: hint="Lancia senza colpire gli spilli"; break;
    case POD_RINGS: hint="Ruota le aperture a ore 12"; break;
    case POD_KNOTS: hint=r->selection<0?"Scambia le stelle, sciogli i nodi":"Scegli la seconda stella"; break;
    case POD_RECALL: hint=r->score?"Continua in ordine":"Ricorda i numeri, poi tocca 1"; break;
    case POD_PEGS: {
        int mask=r->history[r->score], i=r->selection;
        if (pegs_stuck(mask)) hint="Blocco! Tocca il centro";
        else if (i<0) hint="Salta fino a una sola biglia";
        else if (peg_jump(mask,i,(i+2)%10) || peg_jump(mask,i,(i+8)%10)) hint="Tocca la stella";
        else hint="Scegli un'altra biglia";
        break;
    }
    case POD_SONAR: hint=r->moves?"Cerca sulla linea puntinata":"Tocca per cercare la stella"; break;
    default: break;
    }
    if (r->over) hint=r->won?"Hai vinto!":"Fine partita";
    lv_label_set_text(deck.note,hint);
    lv_obj_set_style_text_color(deck.note,lv_color_hex(r->over&&!r->won ? pads[1] : deck_mint),0);
    if (r->kind<=POD_PINS || r->kind==POD_RECALL)
        for (int i=0;i<3;i++) deck_color(deck.cells[1+i],i<r->lives?pads[1]:deck_dim);
}

static void deck_steer(lv_event_t *event)
{
    (void)event;
    if (deck.change || (deck.page!=POD_SHIELD && deck.page!=POD_BOUNCE)) return;
    lv_point_t touch;
    lv_indev_get_point(s_indev,&touch);
    bool started=deck.round.started;
    round_steer(&deck.round,touch.x-233,touch.y-241);
    if (started!=deck.round.started) deck_round_status();
}

static void deck_adventure_status(void)
{
    static const char *const tips[]={
        "Tocca per saltare i ceppi", "Tocca per nuotare in alto", "Tocca la meteora",
        "Cattura solo le dorate", "Tocca la corsia con la stella", "Tocca per posare il blocco"
    };
    adventure_t *a=&deck.adventure;
    lv_label_set_text_fmt(deck.title,"%s   %d/%d",deck_titles[a->kind],a->score,a->goal);
    lv_label_set_text(deck.note,a->over?"Tocca per rigiocare":tips[a->kind-POD_FOX]);
    if (a->over) {
        if (a->won) deck.medals|=1u<<(a->kind-POD_FOX);
        lv_obj_remove_flag(deck.time,LV_OBJ_FLAG_HIDDEN);
        lv_obj_t *msg=lv_obj_get_child(deck.time,0);
        lv_label_set_text(msg,a->won?"Vittoria!":"Fine partita");
        lv_obj_set_style_text_color(msg,lv_color_hex(a->won?0xffdc68:0xff9aad),0);
    }
}

static void deck_picture(int count)
{
    if (!deck.layers) {
#ifdef ESP_PLATFORM
        deck.layers=heap_caps_malloc(sizeof(landscape_t),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
        deck.layers=malloc(sizeof(landscape_t));
#endif
    }
    if (!deck.layers) return;
    if (count) px_menu(deck.layers,deck.menu,count,deck.medals);
    else {
        adv_init(&deck.adventure,deck.page,deck.game.seed);
        px_landscape(deck.layers->sky,deck.page);
        px_motion(deck.layers,&deck.adventure);
    }
    deck.scene=(lv_image_dsc_t){
        .header={.magic=LV_IMAGE_HEADER_MAGIC,.cf=LV_COLOR_FORMAT_RGB565,
                 .w=PX_SIZE,.h=PX_SIZE,.stride=PX_SIZE*sizeof(uint16_t)},
        .data=(const uint8_t *)deck.layers->frame,.data_size=sizeof(pixel_field_t)
    };
    deck.picture=lv_image_create(deck.root);
    lv_image_set_src(deck.picture,&deck.scene);
    lv_image_set_antialias(deck.picture,false);
    lv_image_set_scale(deck.picture,512);
    lv_obj_center(deck.picture);
    lv_obj_remove_flag(deck.picture,LV_OBJ_FLAG_CLICKABLE);
}

#include "pod_selector.h"

#ifdef POD_DIRECT
#include "pod_tone_api.h"
#ifndef ESP_PLATFORM
extern bool pod_voice_toggle(void);
extern const char *pod_voice_name(void);
#endif
static int voice_choice, sample_status;
static lv_obj_t *voice_dots[POD_TONES];

static void voice_choice_update(void)
{
    static const char *names[POD_TONES]={"Originale","Calda","Profonda","Chiara","Acuta"};
    lv_label_set_text(deck.time,names[voice_choice]);
    bool current=voice_choice==pod_tone_get();
    deck_label(1,current?"In uso":"Salva",current?deck_dim:deck_mint);
    for (int i=0;i<POD_TONES;i++)
        lv_obj_set_style_bg_color(voice_dots[i],lv_color_hex(i==voice_choice?deck_mint:0x455172),0);
}

static void voice_sample_update(void)
{
    sample_status=pod_tone_preview_status();
    deck_label(0,sample_status>0?"Ferma":"Ascolta",sample_status>0?deck_colors[1]:deck_dim);
    lv_label_set_text(deck.note,sample_status<0?"Anteprima non disponibile":
                      sample_status>0?"Esempio audio":"Timbro di Muse Live");
}

static void voice_controls(void)
{
    voice_choice=pod_tone_get();
    deck.time=deck_text(deck.root,0,-80,"",&lv_font_montserrat_28,0xffffff);
    deck_button(-155,-80,64,62,2,LV_SYMBOL_LEFT,deck_dim);
    deck_button(155,-80,64,62,3,LV_SYMBOL_RIGHT,deck_dim);
    for (int i=0;i<POD_TONES;i++)voice_dots[i]=deck_box(22*i-44,-38,10,10,5,deck_dim);
    deck.cells[0]=deck_button(-84,15,154,60,0,"Ascolta",deck_dim);
    deck.cells[1]=deck_button(84,15,154,60,1,"Salva",deck_dim);
    voice_choice_update();
    voice_sample_update();
    if (!strcmp(pod_brand_id(),"muse") || !strcmp(pod_brand_id(),"muse/live")) {
        deck_text(deck.root,0,95,"Solo per le chiamate\ncon Muse Live",&lv_font_montserrat_16,deck_colors[4]);
    } else {
        deck_text(deck.root,0,69,"OpenRouter a pagamento",&lv_font_montserrat_16,deck_colors[1]);
        bool off=!strcmp(pod_voice_name(),"Disattivata");
        deck_button(0,111,270,46,4,off?"Attiva note vocali":"Disattiva note vocali",deck_dim);
    }
    deck_button(0,176,146,49,-1,"Indietro",deck_dim);
}

static void voice_click(int i)
{
    if (i==0) {
        if (pod_tone_preview_status()>0) pod_tone_cancel();
        else if (!muse_settings_speaker_on() || !muse_settings_volume()) {
            lv_label_set_text(deck.note,"Attiva il volume"); return;
        } else if (!pod_tone_preview(voice_choice)) {
            lv_label_set_text(deck.note,"POD occupato"); return;
        }
        voice_sample_update();
    } else if (i==1) {
        if (!pod_tone_save(voice_choice)) lv_label_set_text(deck.note,"Salvataggio fallito");
        else { voice_choice_update(); lv_label_set_text(deck.note,"Timbro salvato"); }
    } else if (i==2 || i==3) {
        pod_tone_cancel();
        voice_choice=(voice_choice+(i==2?POD_TONES-1:1))%POD_TONES;
        voice_choice_update();
        voice_sample_update();
    } else if (i==4) {
        if (pod_voice_toggle()) deck_go(CHANNEL);
        else lv_label_set_text(deck.note,"Canale non disponibile");
    }
}
#endif

static void deck_click(lv_event_t *event)
{
    int i = (int)(intptr_t)lv_event_get_user_data(event);
    pod_game_t *g = &deck.game;
    uint32_t now = deck_now();
    if (deck.change) return;
    if (i == -1) {
        deck_go(deck.page == DECK_MENU || (deck.page == TOOLS && deck.direct_tools) ? DECK_CLOSED :
                deck.page > TOOLS && deck.page<=CHANNEL ? TOOLS : DECK_MENU);
        return;
    }
    if (i == -2) { deck_go(deck.page); return; }
    if (i == -3 || i == -4) {
        deck.menu=(deck.menu+(i==-3?3:1))%4;
        deck_go(DECK_MENU);
        return;
    }
    if (deck.page == DECK_MENU || deck.page == TOOLS || deck.page == DECK_CLOSED) {
        if (deck.page == DECK_CLOSED) deck.direct_tools = i == TOOLS;
        deck_go((enum deck_page)i);
        return;
    }
    if (deck.page>=POD_FOX) {
        if (deck.adventure.over) {
            if (!deck.adventure.effect) deck_go(deck.page);
            return;
        }
        lv_point_t touch;
        lv_indev_get_point(s_indev,&touch);
        adv_tap(&deck.adventure,touch.x/2,touch.y/2);
        deck_adventure_status();
        return;
    }
    if (deck.page>=POD_ORBIT) {
        lv_point_t touch;
        lv_indev_get_point(s_indev,&touch);
        round_tap(&deck.round,touch.x-233,touch.y-241);
        deck_round_status();
        lv_obj_invalidate(deck.cells[0]);
        return;
    }
    if (g->finished) {
        if (deck.page == REACT) deck_go(REACT);
        return;
    }
    switch (deck.page) {
    case TRIS: tris_play(g,i); deck_board(); break;
    case LIGHTS: lights_flip(g,i); ++g->moves; deck_board(); break;
    case PAIRS: pairs_play(g,i,now); deck_board(); break;
    case ECHO: {
        if (g->playing) break;
        lv_point_t touch;
        lv_indev_get_point(s_indev,&touch);
        i = echo_pad(touch.x-233,touch.y-241);
        if (i<0) break;
        g->lit = i;
        deck.step_at = now+160;
        lv_obj_invalidate(deck.cells[0]);
        if (i != g->sequence[g->pos]) {
            g->finished = true;
            lv_label_set_text_fmt(deck.note,"Fine  /  %d sequenze",g->round-1);
        } else if (++g->pos == g->round) {
            if (g->round == 24) { g->finished = true; lv_label_set_text(deck.note,"Perfetto!"); }
            else { ++g->round; deck_echo(now); }
        }
        break;
    }
    case MAZE: {
        lv_point_t p;
        lv_indev_get_point(s_indev,&p);
        deck_maze_step(p.x - 233 - (g->pos%9-4)*28, p.y - 248 - (g->pos/9-4)*28);
        deck.step_at = now+500;
        break;
    }
    case REACT:
        g->finished = true;
        if (!g->playing) {
            lv_label_set_text(deck.note,"Troppo presto!");
            deck_react("Riprova",pads[1]);
        } else {
            lv_label_set_text_fmt(deck.note,"Tempo  /  %d ms",(int)(now-g->next));
            deck_react("Bravo!",deck_mint);
        }
        break;
    case WATCH:
    case COUNTDOWN:
        if (i) {
            if (deck.running) break;
            int seconds = (int)(deck.goal/1000) + (i == 1 ? -10 : 10);
            if (seconds >= 10 && seconds <= 5990) deck.goal = seconds*1000;
            deck.elapsed = 0;
            lv_label_set_text(deck.note,"Durata");
            deck_label(0,"Avvia",deck_mint);
        } else {
            if (deck.running) deck.elapsed += now - deck.started;
            else {
                if (deck.page == COUNTDOWN && deck.elapsed >= deck.goal) deck.elapsed = 0;
                deck.started = now;
            }
            deck.running = !deck.running;
            lv_label_set_text(deck.note,deck.running ? "In corso" : "In pausa");
            deck_label(0,deck.running ? "Pausa" : "Riprendi",deck_mint);
        }
        deck_clock(now);
        break;
    case VOLUME: {
        int level = muse_settings_volume() + (i ? 5 : -5);
        level = level < 0 ? 0 : level > 100 ? 100 : level;
        muse_audio_set_volume(level);
        muse_settings_set_volume(level);
        muse_settings_set_speaker_on(level > 0);
        lv_label_set_text_fmt(deck.time,"%d%%",level);
        break;
    }
    case CHANNEL:
#ifdef POD_DIRECT
        voice_click(i);
#elif defined(ESP_PLATFORM)
        if (pod_voice_toggle()) deck_go(CHANNEL);
        else lv_label_set_text(deck.note,"Scegli un modello dal logo");
#endif
        break;
    default: break;
    }
}

static void deck_build(uint32_t now)
{
    pod_game_t *g = &deck.game;
#ifdef POD_DIRECT
    if (deck.page==CHANNEL) pod_tone_cancel();
#endif
#ifdef ESP_PLATFORM
    if (deck_accel) { deck_accel->stop(deck_accel); deck_accel = NULL; }
    pod_local_active(deck.pending != DECK_CLOSED);
#endif
    if (deck.page==DECK_CLOSED) deck.menu=0;
    deck.page = deck.pending;
    deck.change = false;
    lv_obj_clean(deck.root);
    if (deck.page == DECK_CLOSED) {
        free(deck.layers);
        deck.layers=NULL;
        lv_obj_add_flag(deck.root,LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_obj_remove_flag(deck.root,LV_OBJ_FLAG_HIDDEN);
    *g = (pod_game_t){.seed = now ^ (lv_tick_get()*2654435761u), .lit = -1};
#ifdef ESP_PLATFORM
    g->seed = esp_random();
#endif
    static const char *const groups[]={"Avventure","Classici","Azione","Rompicapo"};
    const int n=deck.page==TOOLS ? 4 : deck.menu>=2 ? 5 : 6;
    if (deck.page==DECK_MENU || deck.page>=POD_FOX)
        deck_picture(deck.page==DECK_MENU?n:0);
    deck.title=deck_text(deck.root,0,-184,deck.page==DECK_MENU ? groups[deck.menu] : deck_titles[deck.page],
                         deck.page>=POD_ORBIT ? &lv_font_montserrat_20 : &lv_font_montserrat_28,0xffffff);
    bool menu = deck.page == DECK_MENU || deck.page == TOOLS;
    if (menu) {
        const int first = n==4 ? COUNTDOWN : px_groups[deck.menu];
        for (int i=0; i<n; ++i) {
            int id = first+i;
            int x = n==5 && i==4 ? 0 : i%2 ? 82 : -82;
            if (n==4) deck_button(x,-61+(i/2)*83,150,73,id,deck_titles[id],deck_colors[i]);
            else {
                lv_obj_t *tile = deck_button(x,-105+(i/2)*91,155,84,id,deck_titles[id],0x1a2446);
                lv_obj_t *label = lv_obj_get_child(tile,0);
                lv_obj_set_style_text_font(label,&lv_font_montserrat_20,0);
                lv_obj_set_style_text_color(label,lv_color_hex(0xf1f6ff),0);
                if (deck.layers) {
                    lv_obj_set_style_bg_opa(tile,LV_OPA_TRANSP,0);
                    lv_obj_set_style_bg_opa(tile,LV_OPA_50,LV_STATE_PRESSED);
                }
                lv_obj_align(label,LV_ALIGN_CENTER,0,deck.layers ? 26 : deck.menu ? 23 : 0);
                if (!deck.layers && deck.menu)
                    lv_obj_add_event_cb(tile,n==5 ? round_icon : menu_icon,LV_EVENT_DRAW_MAIN,(void *)(intptr_t)id);
            }
        }
        if (n!=4) {
            for (int i=0;i<2;++i) {
                lv_obj_t *arrow=deck_button(i?194:-194,0,52,68,-3-i,"",deck_dim);
                lv_obj_add_event_cb(arrow,round_arrow,LV_EVENT_DRAW_MAIN,(void *)(intptr_t)(i?1:-1));
            }
            for (int i=0;i<4;i++)
                deck_box(i*22-33,-157,i==deck.menu?17:7,7,4,i==deck.menu?deck_mint:0x566589);
            deck_button(0,147,208,42,TOOLS,"Strumenti",deck_dim);
        }
        else deck_text(deck.root,0,111,"Timer attivo a pagina aperta",&lv_font_montserrat_16,deck_mint);
        deck_button(0,194,126,40,-1,n==4 ? "Indietro" : "Esci",deck_dim);
        return;
    }
    deck.note = deck_text(deck.root,0,deck.page>=POD_FOX?-152:-143,"",&lv_font_montserrat_16,deck_mint);
#ifdef POD_DIRECT
    if (deck.page==CHANNEL) { voice_controls(); return; }
#endif
    for (int i=0;i<2;++i) {
        lv_obj_t *btn = deck_button(i ? 64 : -64,175,114,50,-1-i,i ? "Reset" : "Menu",deck_dim);
        lv_obj_align(lv_obj_get_child(btn,0),LV_ALIGN_CENTER,13,0);
        lv_obj_add_event_cb(btn,nav_icon,LV_EVENT_DRAW_MAIN,(void *)(intptr_t)(-1-i));
    }
    if (deck.page>=POD_FOX) {
        lv_obj_set_style_bg_color(deck.note,lv_color_hex(0x121a3a),0);
        lv_obj_set_style_bg_opa(deck.note,LV_OPA_COVER,0);
        lv_obj_set_style_radius(deck.note,14,0);
        lv_obj_set_style_pad_hor(deck.note,14,0);
        lv_obj_set_style_pad_ver(deck.note,4,0);
        if (!deck.layers) {
            lv_label_set_text(deck.note,"Memoria insufficiente");
            return;
        }
        lv_obj_align(deck.title,LV_ALIGN_CENTER,0,-194);
        deck.last=now;
        lv_obj_t *play=deck_box(0,7,466,280,0,deck_ink);
        lv_obj_set_style_bg_opa(play,LV_OPA_TRANSP,0);
        lv_obj_add_flag(play,LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(play,deck_click,LV_EVENT_PRESSED,NULL);
        deck.time=deck_box(0,0,230,62,20,deck_ink);
        deck_text(deck.time,0,0,"",&lv_font_montserrat_28,deck_mint);
        lv_obj_add_flag(deck.time,LV_OBJ_FLAG_HIDDEN);
        deck_adventure_status();
        return;
    }
    if (deck.page>=POD_ORBIT) {
        round_init(&deck.round,deck.page,g->seed);
        deck.last=now;
        deck.cells[0]=deck_target(0,8,270,270,0,round_art);
        /* Press on contact for timing games. Dragging along the rim uses the
         * root's pressing handler, and never invokes the volume gesture. */
        lv_obj_remove_event_cb(deck.cells[0],deck_click);
        if (deck.page==POD_SHIELD || deck.page==POD_BOUNCE)
            lv_obj_add_event_cb(deck.cells[0],deck_steer,LV_EVENT_PRESSING,NULL);
        else
            lv_obj_add_event_cb(deck.cells[0],deck_click,deck.page<=POD_PINS ? LV_EVENT_PRESSED : LV_EVENT_SHORT_CLICKED,NULL);
        if (deck.page<=POD_PINS || deck.page==POD_RECALL)
            for (int i=0;i<3;i++) deck.cells[i+1]=deck_box((i-1)*16,-164,10,7,4,pads[1]);
        deck_round_status();
        return;
    }
    switch (deck.page) {
    case TRIS:
    case LIGHTS:
    case PAIRS: {
        int cols = deck.page == PAIRS ? 4 : 3, pitch = cols == 3 ? 87 : 77;
        if (deck.page == TRIS) {
            for (int side=-1;side<=1;side+=2) {
                deck_box(side*44,8,5,243,3,0x465983);
                deck_box(0,side*43+8,243,5,3,0x465983);
            }
        }
        for (int i=0; i<cols*3; ++i)
            deck.cells[i] = deck_target((2*(i%cols)-cols+1)*pitch/2, (i/cols-1)*86+8,
                                       cols==3 ? 82 : 70,82,i,puzzle_icon);
        if (deck.page == PAIRS) pairs_make(g);
        if (deck.page == LIGHTS) {
            for (int i=0; i<7; ++i) lights_flip(g,game_random(g,9));
            if (!lights_left(g)) lights_flip(g,4);
        }
        deck_board();
        break;
    }
    case MAZE: {
        maze_make(g);
        lv_label_set_text(deck.note,"Tocca per raggiungere la stella");
        deck_target(0,15,322,260,0,game_art);
        deck.ball = deck_box(-84,-69,28,28,14,deck_ink);
        lv_obj_set_style_bg_opa(deck.ball,LV_OPA_TRANSP,0);
        lv_obj_add_event_cb(deck.ball,marble,LV_EVENT_DRAW_MAIN,NULL);
        deck.step_at = now + 450;
#ifdef ESP_PLATFORM
        deck_accel = capabilities_registry_find("accel");
        if (deck_accel && deck_accel->start(deck_accel,25) != 0) deck_accel = NULL;
        if (deck_accel) lv_label_set_text(deck.note,"Inclina o tocca verso la stella");
#else
        lv_label_set_text(deck.note,"Usa il pad o tocca il labirinto");
#endif
        break;
    }
    case ECHO:
        deck.cells[0] = deck_target(0,8,268,268,0,game_art);
        deck.time = deck_text(deck.cells[0],0,0,"",&lv_font_montserrat_28,0xffffff);
        deck.step_at = 0;
        for (int i=0; i<24; ++i) g->sequence[i] = game_random(g,4);
        g->round = 1;
        deck_echo(now);
        break;
    case REACT:
        lv_label_set_text(deck.note,"Tocca quando diventa verde");
        g->next = now+1300+game_random(g,3700);
        deck.cells[0] = deck_target(0,8,252,252,0,game_art);
        lv_obj_set_style_radius(deck.cells[0],126,0);
        lv_obj_add_flag(deck.cells[0],LV_OBJ_FLAG_ADV_HITTEST);
        deck.time = deck_text(deck.cells[0],0,48,"Attendi",&lv_font_montserrat_20,deck_colors[1]);
        break;
    case WATCH:
    case COUNTDOWN:
        deck.elapsed = 0; deck.previous = -1; deck.goal = 60000; deck.running = false;
        deck.time = deck_text(deck.root,0,-58,"",&lv_font_montserrat_28,0xffffff);
        deck.cells[0] = deck_button(0,89,204,62,0,"Avvia",deck_mint);
        if (deck.page == COUNTDOWN) {
            deck_button(-64,10,113,51,1,"-10 s",deck_dim);
            deck_button(64,10,113,51,2,"+10 s",deck_dim);
        }
        deck_clock(now);
        break;
    case VOLUME:
        deck.time = deck_text(deck.root,0,-35,"",&lv_font_montserrat_28,deck_mint);
        lv_label_set_text_fmt(deck.time,"%d%%",muse_settings_volume());
        deck_button(-75,55,135,80,0,"-5",deck_dim);
        deck_button(75,55,135,80,1,"+5",deck_mint);
        break;
    case CHANNEL:
#if defined(ESP_PLATFORM) && !defined(POD_DIRECT)
        lv_label_set_text(deck.note,"Tasto blu  /  destinazione");
        deck.time = deck_text(deck.root,0,-38,pod_voice_name(),&lv_font_montserrat_20,deck_mint);
        lv_obj_set_width(deck.time,330);
        lv_obj_set_height(deck.time,76);
        lv_label_set_long_mode(deck.time,LV_LABEL_LONG_DOT);
        deck_button(0,62,255,60,0,"Cambia canale",deck_dim);
        deck_text(deck.root,0,119,"OpenRouter a pagamento",&lv_font_montserrat_16,deck_colors[1]);
#elif !defined(POD_DIRECT)
        deck_text(deck.root,0,0,"Scegli il canale in\nIl mio Muse",&lv_font_montserrat_20,deck_mint);
#endif
        break;
    default: break;
    }
}

static void deck_tick(lv_timer_t *timer)
{
    (void)timer;
    picker_tick();
    if (!deck.page && !deck.change) return;
    uint32_t now = deck_now();
    if (muse_state_asleep() || muse_passcode_ui_covering() || muse_passcode_ui_locked_face() ||
        !lv_obj_has_flag(s_pair,LV_OBJ_FLAG_HIDDEN) || muse_voice_in_call() ||
        lv_tileview_get_tile_active(s_tv) != s_apps) deck_go(DECK_CLOSED);
    if (deck.change) deck_build(now);
#ifdef POD_DIRECT
    if (deck.page==CHANNEL && sample_status!=pod_tone_preview_status()) voice_sample_update();
#endif
    if (deck.page>=POD_FOX) {
        if (!deck.layers) return;
        adventure_t *a=&deck.adventure;
        int score=a->score, lives=a->lives;
        if (adv_update(a,now-deck.last)) {
            px_motion(deck.layers,a);
            lv_obj_invalidate(deck.picture);
        }
        deck.last=now;
        if (score!=a->score || lives!=a->lives) deck_adventure_status();
        return;
    }
    if (deck.page>=POD_ORBIT) {
        round_game_t *r=&deck.round;
        int progress=r->score, lives=r->lives;
        if (round_tick(r,now-deck.last)) lv_obj_invalidate(deck.cells[0]);
        deck.last=now;
        if (r->score!=progress || r->lives!=lives) {
            deck_round_status();
            muse_state_poke();
        }
        return;
    }
    pod_game_t *g = &deck.game;
    if (deck.page==ECHO && deck.step_at && (int32_t)(now-deck.step_at)>=0) {
        deck.step_at = 0;
        g->lit = -1;
        lv_obj_invalidate(deck.cells[0]);
    }
    if (!deck.page || g->finished) return;
    if (deck.page == COUNTDOWN || deck.page == WATCH) {
        if (deck.running) {
            if (now-deck.last > 3000) { muse_state_poke(); deck.last = now; }
            deck_clock(now);
        }
        return;
    }
#ifdef ESP_PLATFORM
    if (deck.page == MAZE && deck_accel && (int32_t)(now-deck.step_at)>=0) {
        float a[3];
        if (deck_accel->read(deck_accel,a)==3) deck_maze_step(-a[0],a[1]);
        deck.step_at = now + 185;
    }
#endif
    if ((int32_t)(now-g->next)<0) return;
    if (deck.page == PAIRS && g->second>=0) { pairs_hide(g); deck_board(); }
    if (deck.page == REACT && !g->playing) {
        g->playing = true; g->next = now;
        deck_react("Ora!",deck_mint);
    }
    if (deck.page == ECHO && g->playing) {
        if (now-deck.last > 3000) { muse_state_poke(); deck.last = now; }
        if (g->lit >= 0) {
            g->lit = -1;
            g->next = now+220;
        } else if (g->pos == g->round) {
            g->playing = false;
            g->pos = 0;
            lv_label_set_text(deck.note,"Ripeti la sequenza");
        } else {
            g->lit = g->sequence[g->pos++];
            g->next = now+470;
        }
        lv_obj_invalidate(deck.cells[0]);
    }
}

static void apps_icon(lv_event_t *e)
{
    pod_pen_t p=art_at(e);
    p.x-=109;
    if((intptr_t)lv_event_get_user_data(e)==TOOLS){
        for(int i=-1;i<=1;i++){
            art_box(p,i*17,0,5,46,2,0x9286da);
            art_box(p,i*17,i?i*10:4,14,10,4,0xd4caff);
        }
    }else{
        art_box(p,0,0,64,43,15,deck_mint);
        art_box(p,-14,0,20,6,2,deck_ink);
        art_box(p,-14,0,6,20,2,deck_ink);
        disc(p,11,5,5,deck_ink);
        disc(p,21,-5,5,deck_ink);
    }
}

static void deck_init(void)
{
    lv_obj_t *launch = lv_obj_create(s_face);
    lv_obj_remove_style_all(launch);
    lv_obj_set_size(launch,66,66);
    lv_obj_align(launch,LV_ALIGN_CENTER,149,139);
    lv_obj_remove_flag(launch,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(launch,picker_open,LV_EVENT_SHORT_CLICKED,NULL);
    lv_obj_set_style_bg_color(s_apps,lv_color_hex(0x070d1d),0);
    lv_obj_set_style_bg_opa(s_apps,LV_OPA_COVER,0);
    lv_obj_set_scrollbar_mode(s_apps,LV_SCROLLBAR_MODE_OFF);
    deck_text(s_apps,0,-148,"POD Arcade",&lv_font_montserrat_28,0xffffff);
    for(int i=0;i<2;++i){
        int id=i?TOOLS:DECK_MENU;
        lv_obj_t *card=pod_card(s_apps,0,i?63:-52,342,100,i?0x292546:0x123737,deck_click,id);
        lv_obj_add_event_cb(card,apps_icon,LV_EVENT_DRAW_MAIN,(void *)(intptr_t)id);
        deck_text(card,15,-12,i?"Strumenti":"Giochi",&lv_font_montserrat_28,0xffffff);
        deck_text(card,15,18,i?"Timer, audio e voce":"22 giochi offline",&lv_font_montserrat_16,i?0xd4caff:deck_mint);
        deck_text(card,142,0,LV_SYMBOL_RIGHT,&lv_font_montserrat_20,i?0xd4caff:deck_mint);
    }
    deck.root = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(deck.root);
    lv_obj_set_size(deck.root,466,466);
    lv_obj_center(deck.root);
    lv_obj_set_style_bg_color(deck.root,lv_color_hex(deck_ink),0);
    lv_obj_set_style_bg_opa(deck.root,LV_OPA_COVER,0);
    lv_obj_remove_flag(deck.root,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(deck.root,LV_OBJ_FLAG_HIDDEN | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(deck.root,deck_steer,LV_EVENT_PRESSING,NULL);
    lv_timer_create(deck_tick,40,NULL);
}
