"""Layout for the 466 px TriviaPOD, applied to generated SDK sources."""

# Project the button centers in web/style.css onto the 214 px display radius.
# The two upper keys sit at ±44° from twelve o'clock, the red key at -133°.
TOP_X, TOP_Y = 149, -154
BOTTOM_X, BOTTOM_Y = 157, 146


def replace_once(source, old, new):
    if source.count(old) != 1:
        raise RuntimeError('Unexpected SDK layout near ' + old[:65])
    return source.replace(old, new)


def compact_home(home):
    # Skip construction entirely so the old button cannot intercept taps or
    # reappear after unlocking. Keep the physical speaker control and mute state.
    home = replace_once(home, 'if (muse_board->audio_init) {\n        s_spk = button_disc',
                        'if (muse_board->audio_init && !muse_board->rim_controls) {\n        s_spk = button_disc')
    return replace_once(home, 'muse_board->rim_controls ? 240 : 330', 'muse_board->rim_controls ? 288 : 330')


def face_layout(ui):
    # Keep the board's left/right mapping. The glyph centers sit at radius
    # 214, with room for an arc just outside and a 288 px reading column.
    ui = replace_once(ui, '#define RIM_ICON_PX 32', '#define RIM_ICON_PX 20')
    ui = replace_once(ui, '#define RIM_ICON_BOX 36', '#define RIM_ICON_BOX 24')
    ui = replace_once(ui, '''    muse_icon_create(box, glyph, RIM_ICON_PX, color);
    lv_obj_align(box, pos->align, pos->x, pos->y);''', f'''    lv_obj_t *icon = muse_icon_create(box, glyph, RIM_ICON_PX, color);
#if MUSE_HOME_UI
    (void)icon;
#else
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_16, 0);
#endif
    int x = pos->y < 0 ? {TOP_X} : {BOTTOM_X};
    lv_obj_align(box, LV_ALIGN_CENTER, pos->x < 0 ? -x : x, pos->y < 0 ? {TOP_Y} : {BOTTOM_Y});''')
    ui = replace_once(ui, '    muse_icon_set(lv_obj_get_child(box, 0), glyph, RIM_ICON_PX, color);',
                      '''    lv_obj_t *img = lv_obj_get_child(box, 0);
    muse_icon_set(img, glyph, RIM_ICON_PX, color);
#if MUSE_HOME_UI
    /* The muted speaker only ships with a 32 px mask. */
    lv_image_set_scale(img, glyph == MUSE_ICON_VOLUME_OFF ? 160 : 256);
#endif''')
    # The simulator's home used to reserve an entire column for the volume disc.
    ui = replace_once(ui, '        s_canvas_px = s_hg.muse_px;', '''        if (muse_board->rim_controls) {
            s_hg.muse_px = 320;
            s_hg.muse_y = 26;
            s_hg.date_top -= 14;
            s_hg.hold_d = 256;
        }
        s_canvas_px = s_hg.muse_px;''')
    ui = replace_once(ui, 'muse_board->rim_controls ? 13 * 16 / cw', 'muse_board->rim_controls ? 288 / cw')
    # The voice pager and the label must agree on the same pixel bounds.
    # Fit the avatar between the upper status line and the first line of text.
    start = ui.index('    const lv_font_t *font = caption_font();', ui.index('static void build_answer('))
    end = ui.index('    s_ring_in = ring_in;', start)
    ui = ui[:start] + '''    static lv_font_t spoken_font;
    const lv_font_t *font = reply_font(&lv_font_montserrat_16, &spoken_font);
    int cw = lv_font_get_glyph_width(font, 'M', ' ');
    int pitch = lv_font_get_line_height(font) + CAPTION_LINE_SPACE;
    answer_layout_t *l = &s_answers[ANSWER_HEARD];
    l->own_font = true;
    l->font = font;
    l->scale = 1;
    l->align = LV_TEXT_ALIGN_CENTER;
    int cols = 288 / cw;
    int bottom = reply_bottom(cols * cw, ring_in);
    int top = bottom - (6 * pitch - CAPTION_LINE_SPACE);
    set_reply_box(l, cols, 6, top, cw, pitch);
    int safe_top = (s_home ? 32 : 58) - s_h / 2;
    l->px = (top - 8 - safe_top) & ~1;
    l->y = safe_top + l->px / 2;
    int art_bottom;

''' + ui[end:]
    ui = replace_once(ui, 'lv_label_set_long_mode(s_reply_lbl, LV_LABEL_LONG_MODE_WRAP);',
                      'lv_label_set_long_mode(s_reply_lbl, LV_LABEL_LONG_MODE_DOTS);')
    ui = replace_once(ui, '        s_answers[ANSWER_READ].hides[0] = s_state_lbl;',
                      '''        s_answers[ANSWER_HEARD].hides[0] = s_state_lbl;
        s_answers[ANSWER_HEARD].hides[1] = s_name_lbl;
        s_answers[ANSWER_READ].hides[0] = s_state_lbl;''')
    ui = replace_once(ui, 'add_hides(&s_answers[ANSWER_HEARD], 0);', 'add_hides(&s_answers[ANSWER_HEARD], 2);')
    return ui
