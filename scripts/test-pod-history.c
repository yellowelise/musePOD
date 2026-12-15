
#include "muse_link.h"
const char *pod_brand_id(void) { return "muse"; }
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
        "\"payload\":{\"is_thread\":false}}]}}", more ? "true" : "false", seq, role, text);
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
    const answer_layout_t *voice = &s_answers[ANSWER_HEARD];
    assert(voice->lines == 6 && voice->w >= 270);
    assert(voice->y + voice->px / 2 + 8 <= voice->top);
    assert(fits_across(voice->w, voice->top + voice->h, s_ring_in));
    lv_obj_t *hints[] = {s_ptt_hint, s_spk_hint, s_pwr_hint, brand_view};
    const float angles[] = {44, -44, -133, 133};
    for (size_t i = 0; i < sizeof(hints) / sizeof(hints[0]); i++) {
        lv_area_t box;
        lv_obj_get_coords(hints[i], &box);
        int size = lv_area_get_width(&box);
        assert(size == lv_area_get_height(&box) && size == (hints[i] == brand_view ? 34 : 24));
        if (hints[i] != brand_view) {
            lv_obj_t *icon = lv_obj_get_child(hints[i], 0);
            assert(lv_obj_get_style_text_font(icon, LV_PART_MAIN) == &lv_font_montserrat_20);
            assert(lv_obj_get_width(icon) <= size && lv_obj_get_height(icon) <= size);
        }
        int x = box.x1 + size / 2 - s_w / 2, y = box.y1 + size / 2 - s_h / 2;
        float rad = angles[i] * 0.017453293f;
        assert(fabsf(x - 214 * sinf(rad)) < 1 && fabsf(y + 214 * cosf(rad)) < 1);
        int half = hints[i] == brand_view ? (size * lv_image_get_scale(brand_view) + 511) / 512 : size / 2;
        assert(y + half <= voice->top || abs(x) - half >= voice->w / 2);
        assert(y + half <= s_answers[ANSWER_READ].top || abs(x) - half >= s_answers[ANSWER_READ].w / 2);
        assert(hypotf(abs(x) + half, abs(y) + half) < s_w / 2);
    }
    int volume = muse_settings_volume();
    turn(-45, 90);
    assert(muse_settings_volume() == volume + 25);
    turn(45, -90);
    assert(muse_settings_volume() == volume);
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
    muse_state_set_asleep(true);
    assert(update_sleep());
    assert(lv_tileview_get_tile_active(s_tv) == s_face && !lv_label_get_text(reader_body())[0]);
    puts("POD chat: passed");
    return 0;
}
