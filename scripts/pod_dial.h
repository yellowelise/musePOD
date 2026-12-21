/* LVGL thread only. Shared by the TriviaPOD and the SDL display. */
extern void pod_history_step(int direction);
#ifdef ESP_PLATFORM
#include "pod_endpoint.h"
#endif
#ifdef POD_LUA
#include "pod_store_view.h"
#else
#include "pod_arcade.h"
#endif
static lv_indev_read_cb_t dial_read_panel;
static lv_obj_t *dial_glow, *dial_light;
static lv_style_t dial_focus;
static struct {
    enum { DIAL_IDLE, DIAL_PENDING, DIAL_NATIVE, DIAL_TURN, DIAL_STOP } phase;
    lv_obj_t *tile;
    int x, y, level;
    float degrees;
    uint32_t started;
} dial;

static lv_obj_t *dial_list(void)
{
    /* The SDK creates each settings page on demand. Only the visible page's
       vertical list participates. The text editor retains its own keyboard. */
    if (!strcmp(muse_settings_ui_page_name(), "text")) return NULL;
    for (uint32_t i = 0; i < lv_obj_get_child_count(s_settings); ++i) {
        lv_obj_t *page = lv_obj_get_child(s_settings, i);
        if (lv_obj_has_flag(page, LV_OBJ_FLAG_HIDDEN)) continue;
        for (uint32_t j = 0; j < lv_obj_get_child_count(page); ++j) {
            lv_obj_t *list = lv_obj_get_child(page, j);
            if (!lv_obj_has_flag(list, LV_OBJ_FLAG_HIDDEN) &&
                lv_obj_has_flag(list, LV_OBJ_FLAG_SCROLLABLE) &&
                lv_obj_get_scroll_dir(list) == LV_DIR_VER) return list;
        }
    }
    return NULL;
}

static void dial_option(int direction)
{
    lv_obj_t *list = dial_list();
    if (!list) return;
    lv_obj_update_layout(list);
    int n = (int)lv_obj_get_child_count(list), current = -1, first = -1, last = -1;
    int top = lv_obj_get_scroll_y(list), height = lv_obj_get_height(list);
    for (int i = 0; i < n; ++i) {
        lv_obj_t *row = lv_obj_get_child(list, i);
        if (lv_obj_has_flag(row, LV_OBJ_FLAG_HIDDEN)) continue;
        int y = lv_obj_get_y(row) - top;
        if (y + lv_obj_get_height(row) <= 0 || y >= height - 32) continue;
        if (first < 0) first = i;
        last = i;
        if (lv_obj_has_state(row, LV_STATE_USER_4)) current = i;
    }
    if (first < 0) return;
    int next = current < 0 ? (direction > 0 ? first : last) : current + direction;
    while (next >= 0 && next < n &&
           lv_obj_has_flag(lv_obj_get_child(list, next), LV_OBJ_FLAG_HIDDEN)) next += direction;
    if (next < 0 || next >= n) return;
    for (int i = 0; i < n; ++i) {
        lv_obj_t *row = lv_obj_get_child(list, i);
        if (lv_obj_has_state(row, LV_STATE_USER_4)) {
            lv_obj_remove_state(row, LV_STATE_USER_4);
            lv_obj_remove_style(row, &dial_focus, LV_STATE_USER_4);
        }
    }
    lv_obj_t *row = lv_obj_get_child(list, next);
    lv_obj_add_style(row, &dial_focus, LV_STATE_USER_4);
    lv_obj_add_state(row, LV_STATE_USER_4);
    int target = lv_obj_get_y(row) - (height - lv_obj_get_height(row)) / 2;
    int max = top + lv_obj_get_scroll_bottom(list);
    if (target > max) target = max;
    lv_obj_scroll_to_y(list, target > 0 ? target : 0, LV_ANIM_OFF);
}

static bool dial_uncovered(void)
{
    if (picker.root || deck.page || !s_tv || s_dark || muse_state_asleep() || muse_passcode_ui_covering() ||
        muse_passcode_ui_locked_face() || muse_menu_is_open() || muse_options_ui_open() ||
        s_image_dsc.data || !lv_obj_has_flag(s_cover, LV_OBJ_FLAG_HIDDEN) ||
        !lv_obj_has_flag(s_pair, LV_OBJ_FLAG_HIDDEN)) return false;
    return true;
}

/* Observe the pointer without capturing it. A swipe or rim turn owns its
 * gesture as soon as it moves beyond the normal touch slop. */
static bool pod_reply_touching(void)
{
    return s_indev && lv_indev_get_state(s_indev) == LV_INDEV_STATE_PRESSED &&
           s_swipe.down && !muse_ui_touch_swiped() && !s_volume_swiping &&
           dial_uncovered() && lv_tileview_get_tile_active(s_tv) == s_face &&
           lv_obj_get_scroll_x(s_tv) == lv_obj_get_x(s_face);
}

static lv_obj_t *dial_target(void)
{
    if (!dial_uncovered()) return NULL;
    lv_obj_t *tile = lv_tileview_get_tile_active(s_tv);
    if (!tile || lv_obj_get_scroll_x(s_tv) != lv_obj_get_x(tile)) return NULL;
    if (tile == s_face && s_volume_hint && volume_swipe_allowed()) return tile;
    if (tile == muse_latest_reply_tile()) return tile;
    if (tile == s_settings && dial_list()) return tile;
    return NULL;
}

static void dial_draw(int x, int y)
{
    int angle = (int)lroundf(atan2f(y, x) * 57.29578f) + 360;
    lv_arc_set_angles(dial_glow, (angle - 14) % 360, (angle - 14) % 360 + 28);
    lv_arc_set_angles(dial_light, (angle - 7) % 360, (angle - 7) % 360 + 14);
    lv_obj_remove_flag(dial_glow, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(dial_light, LV_OBJ_FLAG_HIDDEN);
}

static void dial_finish(void)
{
    if (dial.phase != DIAL_TURN) return;
    lv_obj_add_flag(dial_glow, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(dial_light, LV_OBJ_FLAG_HIDDEN);
    if (dial.tile == s_face && dial.level != muse_settings_volume())
        muse_settings_set_volume(dial.level); /* one flash write at release */
}

static void dial_step(float change)
{
    dial.degrees += change;
    if (dial.tile == s_face) {
        int step = (int)lroundf(dial.degrees / 3.6f);
        int level = dial.level + step;
        level = level < 0 ? 0 : level > 100 ? 100 : level;
        /* Discard overshoot, but keep small steps back into the range. */
        dial.degrees -= step * 3.6f;
        if ((level == 0 && dial.degrees < 0) || (level == 100 && dial.degrees > 0))
            dial.degrees = 0;
        if (level != dial.level) {
            muse_audio_set_volume(level);
            bool on = muse_settings_speaker_on();
            if ((!level && on) || (!on && level > dial.level)) {
                muse_settings_set_speaker_on(level > 0);
                if (s_speaker) show_speaker(level > 0);
            }
            dial.level = level;
            muse_ui_show_volume_hint(level);
        }
        return;
    }
    while (fabsf(dial.degrees) >= 30.0f) {
        int direction = dial.degrees > 0 ? 1 : -1;
        dial.degrees -= 30.0f * direction;
        if (dial.tile == s_settings) dial_option(direction);
        else pod_history_step(direction);
    }
}

static void dial_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    dial_read_panel(indev, data);
    if (data->state != LV_INDEV_STATE_PRESSED) {
        dial_finish();
        dial.phase = DIAL_IDLE;
        return;
    }
    int x = data->point.x - s_w / 2, y = data->point.y - s_h / 2;
    int radius2 = x * x + y * y;
    if (dial.phase == DIAL_IDLE) {
        dial.phase = DIAL_NATIVE;
        if (radius2 < 186 * 186 || radius2 > 238 * 238) return;
        dial.tile = dial_target();
        if (!dial.tile) return;
        dial.phase = DIAL_PENDING;
        dial.x = x; dial.y = y;
        dial.started = lv_tick_get();
        return;
    }
    if (dial.phase == DIAL_NATIVE) return;
    if (dial.phase == DIAL_STOP) { data->state = LV_INDEV_STATE_RELEASED; return; }
    /* The signed angle between consecutive vectors also works across midnight. */
    float delta = atan2f(dial.x * y - dial.y * x, dial.x * x + dial.y * y) * 57.29578f;
    if (dial.phase == DIAL_PENDING) {
        float radial = fabsf(sqrtf(radius2) - sqrtf(dial.x * dial.x + dial.y * dial.y));
        if (lv_tick_elaps(dial.started) >= 240 || dial_target() != dial.tile ||
            (radial > 12 && radial > fabsf(delta) * 2.5f)) {
            dial.phase = DIAL_NATIVE;
            return;
        }
        if (fabsf(delta) < 4.0f) {
            data->point.x = dial.x + s_w / 2;
            data->point.y = dial.y + s_h / 2;
            return;
        }
        /* Cancel the original press before LVGL can turn it into a click,
           a tile swipe or a long press. Consume this finger until lift. */
        lv_indev_wait_release(indev);
        s_press_us = 0;
        s_swipe.down = false;
        dial.phase = DIAL_TURN;
        dial.degrees = 0;
        dial.level = muse_settings_volume();
    }
    data->state = LV_INDEV_STATE_RELEASED;
    if (dial_target() != dial.tile || radius2 < 155 * 155 || fabsf(delta) > 85.0f) {
        dial_finish();
        dial.phase = DIAL_STOP;
        return;
    }
    if (x != dial.x || y != dial.y) {
        dial_step(delta);
        dial_draw(x, y);
        dial.x = x; dial.y = y;
        muse_state_poke();
    }
}

static lv_obj_t *dial_arc(int width, uint32_t color, lv_opa_t opacity)
{
    lv_obj_t *arc = lv_arc_create(lv_layer_top());
    lv_obj_remove_style_all(arc);
    /* Leave the rim icons and the active provider visible during a turn. */
    lv_obj_set_size(arc, s_w - 4, s_h - 4);
    lv_obj_center(arc);
    lv_obj_remove_flag(arc, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(arc, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_arc_width(arc, width, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(arc, true, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc, lv_color_hex(color), LV_PART_INDICATOR);
    lv_obj_set_style_arc_opa(arc, opacity, LV_PART_INDICATOR);
    return arc;
}

static void dial_init(void)
{
    if (!s_indev || !s_tv || s_w != 466 || s_h != 466) return;
    dial_read_panel = lv_indev_get_read_cb(s_indev);
    if (!dial_read_panel) return;
    lv_style_init(&dial_focus);
    lv_style_set_border_width(&dial_focus, 3);
    lv_style_set_border_color(&dial_focus, lv_color_hex(0x66f5da));
    lv_style_set_border_opa(&dial_focus, LV_OPA_COVER);
    dial_glow = dial_arc(9, 0x28ddcf, LV_OPA_40);
    dial_light = dial_arc(5, 0x93fff1, LV_OPA_COVER);
    lv_indev_set_read_cb(s_indev, dial_read);
    deck_init();
}
