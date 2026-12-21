
#include "muse_link.h"
#define POD_MESSAGES_ONLY
#include "pod_history_page.h"
static bool with_local;
static uint32_t opened_id;
bool pod_saved_start(void){return true;}
int pod_saved_poll(pod_message_t **out){
    if(!with_local)return 0;
    *out=calloc(2,sizeof **out);
    (*out)[0]=(pod_message_t){.at=150,.picture=42,.provider="BFL / FLUX",.text="Foto"};
    (*out)[1]=(pod_message_t){.at=150,.user=true,.provider="BFL / FLUX",.text="Disegna"};
    return 2;
}
bool pod_reopen(uint32_t id){opened_id=id;return true;}
static const char *selected_model="muse";
const char *pod_brand_id(void) { return selected_model; }
static int chosen,preview;
int pod_tone_get(void){return chosen;}
bool pod_tone_save(int i){chosen=i;return true;}
bool pod_tone_preview(int i){preview=i+1;return true;}
void pod_tone_cancel(void){preview=0;}
int pod_tone_preview_status(void){return preview;}
const char *pod_voice_name(void){return "Test";}
bool pod_voice_toggle(void){return true;}
static bool saving;
bool pod_models_request(const pod_model_t *item)
{
    saving=item!=NULL;
    if(item)assert(!strcmp(item->id,"test/three"));
    return true;
}
pod_result_t pod_models_poll(pod_models_t **out)
{
    if(saving){selected_model="test/three";return MODELS_SAVED;}
    pod_models_t *m=calloc(1,sizeof *m+4*sizeof(pod_model_t));
    m->key=true;
    m->count=4;
    m->items[0]=(pod_model_t){.id="muse",.name="Muse",.category="Predefinito"};
    m->items[1]=(pod_model_t){.id="openai/test",.name="GPT demo",.category="Sintesi"};
    m->items[2]=(pod_model_t){.id="qwen/test",.name="Qwen demo",.category="Programmazione"};
    m->items[3]=(pod_model_t){.id="test/three",.name="Test",.category="Immagini"};
    *out=m;
    return MODELS_READY;
}
extern void pod_history_forget(void);
static void *token;
static muse_link_req_cb deliver;
static char url[128];
static int cancelled;
int64_t muse_link_req_open(const char *verb, const char *path, const char *const *headers, bool end,
                           muse_link_req_cb callback, void *ctx)
{
    assert(!strcmp(verb, "GET") && end && headers);
    strcpy(url, path);
    token = ctx;
    deliver = callback;
    return 17;
}
void muse_link_req_cancel(int64_t id) { assert(id == 17); ++cancelled; }

static void reply(int seq, const char *role, const char *text, bool more)
{
    char page[8192];
    int n = snprintf(page, sizeof(page),
        "{\"ok\":true,\"result\":{\"has_more\":%s,\"chat_events\":[{\"seq\":%d,"
        "\"visibility\":\"public\",\"role\":\"%s\",\"display_text\":\"%s\","
        "\"occurred_at_ms\":%d,\"payload\":{\"is_thread\":false}}]}}", more ? "true" : "false", seq, role, text, seq);
    assert(n > 5 && n < (int)sizeof(page));
    deliver(token, 200, (uint8_t *)page, 5, false);
    deliver(token, 0, (uint8_t *)page + 5, n - 5, true);
    advance_reply(200);
}

static lv_obj_t *reader_body(void)
{
    return lv_obj_get_child(lv_obj_get_child(muse_latest_reply_tile(), 2), 0);
}

static void turn(int start, int degrees)
{
    pointer_down = true;
    for (int i = 0; i <= 24; ++i) {
        float angle = (start + degrees * i / 24.0f) * 0.017453293f;
        pointer.x = 233 + lroundf(206 * cosf(angle));
        pointer.y = 233 + lroundf(206 * sinf(angle));
        sim_time_advance_us(16000);
        lv_indev_read(s_indev);
        lv_timer_handler();
    }
    assert(dial.phase == DIAL_TURN);
    assert(!lv_obj_has_flag(dial_light, LV_OBJ_FLAG_HIDDEN));
    pointer_down = false;
    lv_indev_read(s_indev);
    advance_reply(200);
    assert(lv_obj_has_flag(dial_light, LV_OBJ_FLAG_HIDDEN));
}

static int check_round_page(const answer_layout_t *box, const char *text)
{
    int rows = 0, widest = 0;
    for (const char *p = text; *p; ++rows) {
        size_t n = strcspn(p, "\n");
        char line[sizeof pod_page];
        assert(rows < box->lines && n < sizeof line);
        memcpy(line, p, n);
        line[n] = 0;
        lv_point_t size;
        lv_text_get_size(&size, line, box->font, 0, 0, 1000, LV_TEXT_FLAG_NONE);
        if (getenv("POD_PREVIEW")) fprintf(stderr, "%d/%d px %s\n", (int)size.x, box->row_width[rows], line);
        assert(size.x * box->scale <= box->row_width[rows]);
        if (size.x > widest) widest = size.x;
        p += n;
        if (*p) ++p;
    }
    assert(rows == box->lines);
    return widest;
}

static void touch_reply(bool down, int x, int y)
{
    pointer = (lv_point_t){x,y};
    pointer_down = down;
    lv_indev_read(s_indev);
    advance_reply(100);
}

/* Cross the deadline without rendering hundreds of identical frames. */
static void hold_page(void)
{
    const char *first = pod_first;
    pod_since = lv_tick_get() - pod_duration + 800;
    touch_reply(true,233,310);
    assert(pod_reply_held());
    sim_time_advance_us(15000000);
    advance_reply(160);
    assert(pod_reply_held() && pod_first == first && !muse_state_asleep());
    touch_reply(false,233,310);
    assert(!pod_reply_held() && pod_first == first);
    advance_reply(400);
    assert(pod_first == first);
    advance_reply(500);
    assert(pod_first != first);
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    sim_time_reset();
    sim_services_reset();
    lv_init();
    muse_state_init();
    muse_board = sim_board_get();
    assert(muse_ui_start() == ESP_OK);
    dial_read_panel = read_pointer;
    advance_reply(200);
    assert(lv_tileview_get_tile_active(s_tv) == s_face && !token);
    assert(!s_speaker);
    muse_state_set_presence(MUSE_PRESENCE_APPROVAL,"Needs approval");
    advance_reply(250);
    assert(pod_approval && !lv_obj_has_flag(pod_approval,LV_OBJ_FLAG_HIDDEN));
    assert(strstr(lv_label_get_text(pod_approval),"app Muse"));
    if(getenv("POD_PREVIEW"))screenshot("pod-approval.ppm");
    /* A note already waiting on the phone cannot migrate into a call. */
    pod_approval_update(true,true,MUSE_MODE_IDLE);
    assert(strstr(lv_label_get_text(pod_approval),"app Muse"));
    pod_approval_update(false,true,MUSE_MODE_IDLE);
    assert(lv_obj_has_flag(pod_approval,LV_OBJ_FLAG_HIDDEN));
    pod_approval_update(true,true,MUSE_MODE_IDLE);
    assert(strstr(lv_label_get_text(pod_approval),"Tieni il blu"));
    pod_approval_update(true,true,MUSE_MODE_LISTENING);
    assert(lv_obj_has_flag(pod_approval,LV_OBJ_FLAG_HIDDEN));
    muse_state_set_presence(MUSE_PRESENCE_IDLE,"");
    advance_reply(250);
    assert(lv_obj_has_flag(pod_approval,LV_OBJ_FLAG_HIDDEN));
    const answer_layout_t *voice = &s_answers[ANSWER_HEARD];
    assert(voice->lines == 9 && voice->row_width[0] >= 425);
    assert(voice->row_width[6] > 350 && voice->row_width[8] <= 284);
    assert(voice->px < 180 && voice->px >= 108);
    assert(voice->y + voice->px / 2 + 8 <= voice->top);
    lv_obj_t *hints[] = {s_ptt_hint, s_spk_hint, s_pwr_hint, brand_view};
    const float angles[] = {44, -44, -133, 134.6f};
    for (size_t i = 0; i < sizeof(hints) / sizeof(hints[0]); i++) {
        lv_area_t box;
        lv_obj_get_coords(hints[i], &box);
        int size = lv_area_get_width(&box);
        assert(size == lv_area_get_height(&box) && size == (i<2 ? 36 : hints[i] == brand_view ? 34 : 24));
        if (hints[i] != brand_view) {
            lv_obj_t *icon = lv_obj_get_child(hints[i], 0);
            assert(lv_obj_get_style_text_font(icon, LV_PART_MAIN) == (i<2 ? &lv_font_montserrat_28 : &lv_font_montserrat_20));
            assert(lv_obj_get_width(icon) <= size && lv_obj_get_height(icon) <= size);
        }
        int x = box.x1 + size / 2 - s_w / 2, y = box.y1 + size / 2 - s_h / 2;
        float rad = angles[i] * 0.017453293f;
        float radius=hints[i]==s_pwr_hint ? 214 : hints[i]==brand_view ? 205 : 200;
        assert(fabsf(x - radius * sinf(rad)) < 1 && fabsf(y + radius * cosf(rad)) < 1);
        int half = hints[i] == brand_view ? (size * lv_image_get_scale(brand_view) + 511) / 512 : size / 2;
        if(hints[i]==brand_view){
            assert((size * lv_image_get_scale(brand_view) + 128) / 256 == 30);
            assert(hypotf(x,y)+half<=s_w/2-11);
        }
        int height = lv_font_get_line_height(voice->font);
        for (int row = 0; row < voice->lines; ++row) {
            int y0 = voice->top + row * (height + CAPTION_LINE_SPACE);
            int y1 = y0 + height, w = voice->row_width[row];
            assert(hypotf(w/2, y0) <= s_ring_in - 6 && hypotf(w/2, y1) <= s_ring_in - 6);
            assert(y + half < y0 || y - half > y1 || abs(x) - half >= w / 2 + 4);
            assert(s_answers[ANSWER_READ].row_width[row] == w);
        }
        assert(hypotf(abs(x) + half, abs(y) + half) < s_w / 2);
    }
    assert(s_ndots==4 && s_big_y==12);
    if(getenv("POD_PREVIEW"))screenshot("pod-face.ppm");
    bool sound = muse_settings_speaker_on();
    muse_settings_set_speaker_on(true);
    muse_state_set_mode(MUSE_MODE_SPEAKING);
    muse_state_set_caption("Risposta vocale di Muse");
    advance_reply(600);
    assert(s_answer == ANSWER_HEARD && s_muse_src.header.w == voice->px);
    assert(s_muse_y == voice->y && !strcmp(lv_label_get_text(s_reply_lbl), "Risposta vocale di Muse"));
    touch_reply(true,225,250);
    assert(pod_reply_held());
    touch_reply(false,225,250);
    assert(!pod_reply_held());
    muse_state_set_mode(MUSE_MODE_IDLE);
    advance_reply(600);
    assert(s_answer == -1 && s_muse_src.header.w == s_canvas_px);
    selected_model="openai/test";
    pod_reply_show("");
    advance_reply(600);
    assert(s_answer == ANSWER_HEARD && s_muse_src.header.w == voice->px);
    const char *nine="Anteprima del POD\nUna risposta lunga\nlascia spazio al testo.\nL'avatar resta in alto.\nLa quinta riga\ncontinua con la sesta,\npoi con la settima,\nl'ottava e infine\nla nona riga.";
    char full[512];
    snprintf(full,sizeof full,"%s\nÈ già la seconda pagina.",nine);
    pod_reply_show(full);
    advance_reply(600);
    assert(s_answer == ANSWER_HEARD && s_muse_y == voice->y);
    assert(!strcmp(lv_label_get_text(s_reply_lbl),nine));
    lv_point_t measured;
    lv_text_get_size(&measured, nine, voice->font, 0, CAPTION_LINE_SPACE, voice->w, LV_TEXT_FLAG_NONE);
    assert(measured.y == voice->h && measured.x <= voice->w);
    muse_settings_set_speaker_on(false);
    advance_reply(500);
    assert(s_answer == ANSWER_READ && s_muse_src.header.w == voice->px && s_muse_y == voice->y);
    assert(!strcmp(lv_label_get_text(s_reply_lbl),nine));
    hold_page();
    char second[100]="la nona riga.\nÈ già la seconda pagina.";
    muse_text_to_caption(second,sizeof second); /* same font fallback as Muse */
    assert(!strcmp(lv_label_get_text(s_reply_lbl),second));
    hold_page();
    advance_reply(600);
    assert(s_answer == -1 && !pod_reply_active() && s_muse_y == s_big_y);
    const char *story = "Il momento migliore per osservare le stelle arriva quando il cielo diventa buio. "
                        "Scegli un luogo lontano dalle luci dei lampioni e lascia che gli occhi si abituino "
                        "al buio per qualche minuto. Cerca il Grande Carro e segui la linea che unisce "
                        "le due stelle sul bordo esterno del carro. Prolungandola per cinque volte "
                        "troverai la Stella Polare. Ora sei rivolto a nord e alle tue spalle hai il sud.";
    char spoken[sizeof pod_page], continued[sizeof pod_page];
    assert(pod_caption_at(story,0,spoken,sizeof spoken,true));
    assert(check_round_page(voice,spoken)>400);
    assert(strstr(spoken,"il sud."));
    muse_state_set_mode(MUSE_MODE_SPEAKING);
    muse_state_set_caption("%s",spoken);
    advance_reply(600);
    assert(!strcmp(lv_label_get_text(s_reply_lbl),spoken));
    lv_area_t spoken_box;
    lv_obj_get_coords(s_reply_lbl,&spoken_box);
    assert(spoken_box.y1 == s_h/2 + voice->top);
    muse_state_set_mode(MUSE_MODE_IDLE);
    advance_reply(500);
    pod_reply_show(story);
    advance_reply(600);
    assert(!strcmp(lv_label_get_text(s_reply_lbl),spoken));
    if(getenv("POD_PREVIEW"))screenshot("pod-reply.ppm");
    const int rows[] = {10,9,7,5,4};
    const int heights[] = {16,18,22,30,40};
    char long_story[1300], expected[sizeof pod_page];
    snprintf(long_story,sizeof long_story,"%s %s %s",story,story,story);
    pod_reply_show(long_story);
    for (int audio = 0; audio <= 1; ++audio) {
        muse_settings_set_speaker_on(audio);
        advance_reply(300);
        for (int size = 0; size < MUSE_TEXT_SIZES; ++size) {
            muse_settings_set_text_size(size);
            advance_reply(300);
            assert(s_answer == (audio ? ANSWER_HEARD : ANSWER_READ));
            const answer_layout_t *read = &s_answers[s_answer];
            assert(read->px == 152 && read->top == -15 && read->h <= 178);
            assert(read->lines == rows[size] && lv_font_get_line_height(read->font) == heights[size]);
            assert(lv_obj_get_style_text_font(s_reply_lbl,0) == read->font);
            assert(lv_obj_get_height(s_reply_lbl) == read->h);
            assert(read->row_width[0] > read->row_width[read->lines - 1]);
            assert(read->row_width[read->lines-1] <= 280);
            int columns, lines;
            muse_state_page(long_story,&columns,&lines);
            assert(lines == rows[size] && columns > 0);
            assert(pod_caption_at(long_story,0,expected,sizeof expected,true));
            assert(!strcmp(lv_label_get_text(s_reply_lbl),expected));
            assert(check_round_page(read,expected)>340);
            if (getenv("POD_PREVIEW") && audio) {
                char filename[48];
                snprintf(filename,sizeof filename,"pod-font-%d.ppm",size);
                screenshot(filename);
            }
        }
    }
    /* A resize partway through a long answer preserves the reading position. */
    const char *resume = pod_next;
    assert(*resume);
    pod_since -= pod_duration;
    advance_reply(200);
    assert(pod_first == resume);
    muse_settings_set_text_size(MUSE_TEXT_SMALL);
    advance_reply(300);
    assert(pod_first == resume && !strncmp(pod_page,resume,10));
    pod_reply_show(story);
    advance_reply(400);
    assert(!strcmp(lv_label_get_text(s_reply_lbl),spoken));
    char narrow[1001];
    memset(narrow,'i',1000);
    narrow[1000]=0;
    pod_reply_show(narrow);
    advance_reply(250);
    assert(strlen(pod_page)>400 && check_round_page(voice,pod_page)>420 && *pod_next);
    assert(pod_caption_at(narrow,pod_next-pod_text,continued,sizeof continued,true));
    pod_since -= pod_duration;
    advance_reply(200);
    assert(!strcmp(lv_label_get_text(s_reply_lbl),continued));
    pod_reply_show("Interruzione");
    advance_reply(300);
    touch_reply(true,233,140);
    assert(pod_reply_held());
    muse_state_set_mode(MUSE_MODE_LISTENING);
    advance_reply(500);
    assert(!pod_reply_active() && !pod_reply_held() && s_answer == -1 && muse_state_mode(NULL)==MUSE_MODE_LISTENING);
    touch_reply(false,233,140);
    muse_state_set_mode(MUSE_MODE_IDLE);
    muse_settings_set_speaker_on(sound);
    selected_model="muse";
    advance_reply(500);
    assert(lv_obj_get_height(s_state_lbl)>=lv_font_get_line_height(&lv_font_montserrat_28));
    swipe(379,377,379,377);
    assert(picker.root && picker.state==MODELS_READY);
    if(getenv("POD_PREVIEW"))screenshot("pod-models.ppm");
    swipe(343,356,343,356);
    assert(picker.first==3);
    swipe(233,153,233,153);
    assert(!picker.root && !strcmp(pod_brand_id(),"test/three"));
    int volume = muse_settings_volume();
    turn(-45, 90);
    assert(muse_settings_volume() == volume + 25);
    turn(45, -90);
    assert(muse_settings_volume() == volume);
    swipe(435, 230, 46, 230);
    assert(lv_tileview_get_tile_active(s_tv) == s_apps);
    swipe(233,296,233,296);
    assert(deck.page==TOOLS);
    swipe(315,255,315,255);
    assert(deck.page==CHANNEL && !strcmp(lv_label_get_text(deck.time),"Originale"));
    swipe(78,153,78,153);
    assert(voice_choice==POD_HIGH && !chosen);
    swipe(388,153,388,153);
    swipe(388,153,388,153);
    assert(voice_choice==POD_WARM && !chosen);
    bool audible=muse_settings_speaker_on();
    muse_settings_set_speaker_on(false);
    swipe(149,248,149,248);
    assert(!preview);
    muse_settings_set_speaker_on(true);
    swipe(149,248,149,248);
    assert(preview==POD_WARM+1 && !chosen);
    swipe(388,153,388,153);
    assert(!preview && voice_choice==POD_DEEP);
    if(getenv("POD_PREVIEW"))screenshot("pod-tone.ppm");
    swipe(317,248,317,248);
    assert(chosen==POD_DEEP);
    swipe(149,248,149,248);
    swipe(233,409,233,409);
    assert(!preview && deck.page==TOOLS);
    selected_model="muse/live";
    swipe(315,255,315,255);
    assert(voice_choice==POD_DEEP);
    if(getenv("POD_PREVIEW"))screenshot("pod-tone-live.ppm");
    swipe(233,409,233,409);
    muse_settings_set_speaker_on(audible);
    swipe(233,427,233,427);
    assert(!deck.page);
    swipe(435, 230, 46, 230);
    assert(lv_tileview_get_tile_active(s_tv) == s_settings);
    turn(-30, 133);
    lv_obj_t *list = dial_list();
    assert(list && lv_obj_get_scroll_y(list) > 0);
    int offset = lv_obj_get_scroll_y(list);
    turn(103, -95);
    assert(lv_obj_get_scroll_y(list) < offset);
    assert(!muse_settings_ui_in_subpage() && muse_settings_volume() == volume);
    swipe(56, 233, 413, 233);
    assert(lv_tileview_get_tile_active(s_tv) == s_apps);
    swipe(56, 233, 413, 233);
    assert(lv_tileview_get_tile_active(s_tv) == s_face);
    swipe(56, 233, 413, 233);
    assert(lv_tileview_get_tile_active(s_tv) == muse_latest_reply_tile());
    assert(!strcmp(url, "/chat/history?limit=1"));
    reply(108, "assistant", "Puoi rileggere i messaggi qui sul quadrante. Tocca Prima per tornare indietro.", true);
    assert(strstr(lv_label_get_text(reader_body()), "quadrante"));
    screenshot(argv[1]);
    turn(200, -36);
    assert(strstr(url, "before_seq=108"));
    reply(107, "tool", "hidden", true);
    assert(strstr(url, "before_seq=107"));
    assert(!strstr(lv_label_get_text(reader_body()), "hidden"));
    char long_text[4200] = "";
    for (int i = 0; i < 95; ++i) strcat(long_text, "Testo lungo da leggere sul display. ");
    reply(106, "user", long_text, false);
    assert(strstr(lv_label_get_text(reader_body()), "Testo lungo"));
    turn(164, 36);
    assert(strstr(lv_label_get_text(reader_body()), "quadrante"));
    turn(164, -36);
    assert(strstr(lv_label_get_text(reader_body()), "Testo lungo"));
    swipe(210, 302, 210, 125);
    assert(lv_obj_get_scroll_y(lv_obj_get_parent(reader_body())) > 0);
    swipe(322, 384, 322, 384);
    assert(strstr(lv_label_get_text(reader_body()), "quadrante"));
    swipe(233, 384, 233, 384);
    void *old = token;
    swipe(407, 230, 52, 230);
    assert(lv_tileview_get_tile_active(s_tv) == s_face && cancelled);
    assert(!lv_label_get_text(reader_body())[0]);
    swipe(56, 230, 413, 230);
    deliver(old, 403, NULL, 0, true);
    reply(111, "user", "Nuovo", false);
    assert(!strcmp(lv_label_get_text(reader_body()), "Nuovo"));
    pod_history_forget();
    advance_reply(200);
    assert(!strstr(lv_label_get_text(reader_body()), "Nuovo"));
    swipe(233, 384, 233, 384);
    deliver(token, 403, NULL, 0, true);
    advance_reply(200);
    assert(strstr(lv_label_get_text(reader_body()), "non consentito"));
    swipe(233, 384, 233, 384);
    for (int i = 0; i < 20; ++i) {
        if (i) swipe(144, 384, 144, 384);
        reply(200 - i, "assistant", "Leggi qui", true);
        assert(!strcmp(lv_label_get_text(reader_body()), "Leggi qui"));
    }
    void *last = token;
    swipe(144, 384, 144, 384);
    assert(token == last);
    assert(lv_obj_has_state(lv_obj_get_child(muse_latest_reply_tile(), 3), LV_STATE_DISABLED));
    with_local=true;
    swipe(233,384,233,384);
    reply(200,"assistant","Recente",true);
    assert(!strcmp(lv_label_get_text(reader_body()),"Recente"));
    swipe(144,384,144,384);
    reply(100,"assistant","Vecchio",false);
    assert(!strcmp(lv_label_get_text(reader_body()),"Foto"));
    assert(strstr(lv_label_get_text(lv_obj_get_child(muse_latest_reply_tile(),1)),"BFL / FLUX"));
    swipe(233,170,233,170);
    assert(opened_id==42);
    swipe(144,384,144,384);
    assert(!strcmp(lv_label_get_text(reader_body()),"Disegna"));
    swipe(144,384,144,384);
    assert(!strcmp(lv_label_get_text(reader_body()),"Vecchio"));
    swipe(233,384,233,384);
    deliver(token,403,NULL,0,true);
    advance_reply(200);
    assert(!strcmp(lv_label_get_text(reader_body()),"Foto"));
    muse_state_set_asleep(true);
    assert(update_sleep());
    assert(lv_tileview_get_tile_active(s_tv) == s_face && !lv_label_get_text(reader_body())[0]);
    puts("POD chat: passed");
    return 0;
}
