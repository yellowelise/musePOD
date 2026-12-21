"""Layout for the 466 px TriviaPOD, applied to generated SDK sources."""
from pathlib import Path

# Keep the larger upper icons inside the round panel.
# The two upper keys sit at ±44° from twelve o'clock, the red key at -133°.
TOP_X, TOP_Y = 139, -144
BOTTOM_X, BOTTOM_Y = 157, 146
# Keep the badge inside the ring while leaving space for the last reply rows.
BRAND_X, BRAND_Y, BRAND_SIZE = 146, 144, 30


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


def face_layout(ui, component):
    # Keep the lower controls at the same coordinates used by the text layout.
    ui = replace_once(ui, '    lv_obj_set_size(box, RIM_ICON_BOX, RIM_ICON_BOX);',
                      '''    int side = pos->y < 0 ? RIM_ICON_BOX : 24;
    lv_obj_set_size(box, side, side);''')
    ui = replace_once(ui, '    muse_icon_create(box, glyph, RIM_ICON_PX, color);',
                      '''    lv_obj_t *icon = muse_icon_create(box, glyph, pos->y < 0 ? RIM_ICON_PX : 24, color);
#if !MUSE_HOME_UI
    if (pos->y < 0) lv_obj_set_style_text_font(icon, &lv_font_montserrat_28, 0);
#else
    (void)icon;
#endif''')
    ui = replace_once(ui, '    lv_obj_align(box, pos->align, pos->x, pos->y);',
                      f'''    int x = pos->y < 0 ? {TOP_X} : {BOTTOM_X};
    lv_obj_align(box, LV_ALIGN_CENTER, pos->x < 0 ? -x : x, pos->y < 0 ? {TOP_Y} : {BOTTOM_Y});''')
    # Reserve one full font line for state and name. The SDK's fixed 16 px
    # height clipped the descenders even with the original 20 px font.
    ui = ui.replace('make_label(status, &lv_font_montserrat_14, COLOR_DIM)',
                    'make_label(status, &lv_font_montserrat_20, 0xc3cfdd)')
    for old, new in (
        ('make_label(status, &lv_font_unscii_8, COLOR_DIM)', 'make_label(status, &lv_font_montserrat_20, 0xc3cfdd)'),
        ('muse_lang_label_font(buf, &lv_font_unscii_8)', 'muse_lang_label_font(buf, &lv_font_montserrat_20)'),
        ('p.usb ? (s_small ?', 'p.usb ? (s_small || muse_board->rim_controls ?'),
        ('} else if (s_small) {\n        snprintf(buf, sizeof(buf), "%s%d%%"', '} else if (s_small || muse_board->rim_controls) {\n        snprintf(buf, sizeof(buf), "%s%d%%"'),
        ('rim_controls ? 40 : s_small', 'rim_controls ? 27 : s_small'),
        ('rim_controls ? 64 :', 'rim_controls ? 55 :'),
        ('rim_controls ? 88 :', 'rim_controls ? 91 :'),
        ('s_small ? 10 : 14);', 's_small ? 10 : 20);'),
        ('s_small ? &lv_font_unscii_8 : &lv_font_montserrat_20, 0xffffff);', 's_small ? &lv_font_unscii_8 : &lv_font_montserrat_28, 0xffffff);'),
        ('muse_lang_label_font(shown, s_small ? &lv_font_unscii_8 : &lv_font_montserrat_20)',
         'muse_lang_label_font(shown, s_small ? &lv_font_unscii_8 : &lv_font_montserrat_28)'),
        ('lv_obj_set_size(s_state_lbl, 280, lv_font_get_line_height(&lv_font_unscii_16));',
         '''lv_obj_set_size(s_state_lbl, 264, lv_font_get_line_height(&lv_font_montserrat_28));
        lv_obj_set_style_text_align(s_state_lbl, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_align(s_name_lbl, LV_TEXT_ALIGN_CENTER, 0);'''),
        ('lv_obj_set_size(s_name_lbl, 280, lv_font_get_line_height(&lv_font_unscii_16));',
         'lv_obj_set_size(s_name_lbl, 280, LV_SIZE_CONTENT);'),
        ('s_big_y = s_hg.muse_y;\n    }', 's_big_y = s_hg.muse_y;\n    } else if (muse_board->rim_controls) {\n        s_big_y = 12;\n    }'),
    ):
        ui = replace_once(ui, old, new)
    # The simulator's home used to reserve an entire column for the volume disc.
    ui = replace_once(ui, '        s_canvas_px = s_hg.muse_px;', '''        if (muse_board->rim_controls) {
            s_hg.muse_px = 320;
            s_hg.muse_y = 40;
            s_hg.date_top -= 14;
            s_hg.hold_d = 256;
        }
        s_canvas_px = s_hg.muse_px;''')
    # Measure each line at its outermost edge. Leave room for the bottom
    # buttons only where their vertical span overlaps the text.
    ui = replace_once(ui, '    int cols, lines;          /* the reply\'s page */',
                      '    int cols, lines;\n    uint16_t row_width[12];')
    start = ui.index('/* Whether a reply `w` px wide fits')
    end = ui.index('/* The hint icons a layout', start)
    ui = ui[:start] + f'''static void pod_size_reply(answer_layout_t *l, int top, int height)
{{
    const int gap = CAPTION_LINE_SPACE * l->scale;
    const int pitch = lv_font_get_line_height(l->font) * l->scale + gap;
    const int radius = s_ring_in - 6;
    l->top = top;
    l->w = 2 * radius;
    l->cols = l->w / (lv_font_get_glyph_width(l->font, 'M', ' ') * l->scale);
    l->lines = (height + gap) / pitch;
    if (l->lines > (int)(sizeof l->row_width / sizeof l->row_width[0]))
        l->lines = sizeof l->row_width / sizeof l->row_width[0];
    l->h = l->lines * pitch - gap;
    const int button = 12 + 5; /* power icon half-width plus clearance */
    const int badge = {BRAND_SIZE // 2} + 5;
    for (int i = 0; i < l->lines; ++i) {{
        int y0 = top + i * pitch, y1 = y0 + pitch - gap;
        int dy = abs(y0) > abs(y1) ? abs(y0) : abs(y1);
        int half = (int)sqrtf((float)(radius * radius - dy * dy)) - 1;
        if (y1 >= {BOTTOM_Y} - button && y0 <= {BOTTOM_Y} + button && half > {BOTTOM_X} - button)
            half = {BOTTOM_X} - button;
        if (y1 >= {BRAND_Y} - badge && y0 <= {BRAND_Y} + badge && half > {BRAND_X} - badge)
            half = {BRAND_X} - badge;
        l->row_width[i] = 2 * half;
    }}
}}

''' + ui[end:]
    # Use one type scale for both kinds of answer. The SDK's XL fallback
    # on rim-control boards is an unscaled 16px bitmap font.
    start = ui.index('/*\n * The read layout for Text size')
    end = ui.index('static void build_answer(', start)
    ui = ui[:start] + f'''static void layout_read(int size)
{{
    static lv_font_t copies[MUSE_TEXT_SIZES];
    static const lv_font_t *const fonts[MUSE_TEXT_SIZES] = {{
        [MUSE_TEXT_XSMALL] = &lv_font_montserrat_14,
        [MUSE_TEXT_SMALL] = &lv_font_montserrat_16,
        [MUSE_TEXT_MEDIUM] = &lv_font_montserrat_20,
        [MUSE_TEXT_LARGE] = &lv_font_montserrat_28,
        [MUSE_TEXT_XLARGE] = &lv_font_montserrat_36,
    }};
    answer_layout_t *l = &s_answers[ANSWER_READ];
    s_read_size = size;
    l->own_font = true;
    l->font = reply_font(fonts[size], &copies[size]);
    l->scale = 1;
    /* Stop at the lower edge of the button clearance, above the page dots. */
    pod_size_reply(l, s_read_top, {BOTTOM_Y} + 17 - s_read_top);
    s_answers[ANSWER_HEARD] = *l;
}}

''' + ui[end:]
    # The avatar keeps its existing footprint. Short pages start at the same
    # height as long ones so the wider first lines never slide down the circle.
    start = ui.index('    const lv_font_t *font = caption_font();', ui.index('static void build_answer('))
    end = ui.index('    s_reply_lbl = make_label(face, font, COLOR_CAPTION);', start)
    ui = ui[:start] + '''    answer_layout_t *l = &s_answers[ANSWER_READ];
    l->align = LV_TEXT_ALIGN_CENTER;
    s_ring_in = ring_in;
    int safe_top = 58 - s_h / 2;
    l->px = 152;
    l->y = safe_top + l->px / 2;
    s_read_top = safe_top + l->px + 8;
    layout_read(muse_settings_text_size());
    const lv_font_t *font = l->font;
''' + ui[end:]
    start = ui.index('            if (s_page_for == ANSWER_READ) {')
    end = ui.index('        if (layout != s_page_for) {', start)
    ui = ui[:start] + '''            s_page_for = -1;   /* refresh the voice cursor's page bounds */
            relaid = s_answer >= 0;
        }
''' + ui[end:]
    ui = replace_once(ui, 'lv_label_set_long_mode(s_reply_lbl, LV_LABEL_LONG_MODE_WRAP);',
                      'lv_label_set_long_mode(s_reply_lbl, LV_LABEL_LONG_MODE_DOTS);')
    ui = replace_once(ui, '        s_answers[ANSWER_READ].hides[0] = s_state_lbl;',
                      '''        s_answers[ANSWER_HEARD].hides[0] = s_state_lbl;
        s_answers[ANSWER_HEARD].hides[1] = s_name_lbl;
        s_answers[ANSWER_READ].hides[0] = s_state_lbl;''')
    ui = replace_once(ui, 'add_hides(&s_answers[ANSWER_HEARD], 0);', 'add_hides(&s_answers[ANSWER_HEARD], 2);')
    # Muting should not move the avatar. Keep explicit accessibility sizes.
    start = ui.index('        if (answer == ANSWER_READ) {', ui.index('        lv_label_set_text(lbl, shown);'))
    end = ui.index('#if CONFIG_MUSE_SMALL_FULL_REPLY', start)
    ui = ui[:start] + ui[end:]
    ui = replace_once(ui, '    muse_theme_lvgl_init();', '''    if (muse_board->rim_controls) muse_settings_set_text_size_default(MUSE_TEXT_SMALL);
    muse_theme_lvgl_init();''')
    # Use the SDK's word breaks and kerning on both targets. Consume only the
    # current page on the UI thread, even when the answer is many KB long.
    chat = (component / 'muse_chat_text.c').read_text()
    wrap = chat[chat.index('/* The code point of the UTF-8'):chat.index('/*\n * Wraps `text`')]
    wrap = wrap.replace('s_glyph_px(', 'reply_glyph_px(')
    pager = Path(__file__).with_name('pod_reply.h').read_text()
    start = ui.index('/* Live captions are a rolling tail')
    end = ui.index('/* Switches to answer layout', start)
    ui = ui[:start] + wrap + pager + '\n' + ui[end:]
    # Also constrain unpaged status/transcript text. A live call shows the
    # latest page while a voice note starts with its opening words.
    start = ui.index('        if (answer >= 0 && muse_voice_in_call()) {')
    end = ui.index('        lv_label_set_text(lbl, shown);', start)
    ui = ui[:start] + '''        if (answer >= 0 && shown == caption && *shown &&
            pod_caption_at(shown, muse_voice_in_call() ? SIZE_MAX : 0, pod_page, sizeof pod_page, false)) {
            shown = pod_page;
        }
''' + ui[end:]
    anchor = '    muse_mode_t mode = muse_state_mode(&mode_t);'
    ui = replace_once(ui, anchor, '    pod_reply_tick();\n' + anchor)
    anchor = '            answer = layout;   /* no reply text on the locked face */'
    return replace_once(ui, anchor, anchor + '''
            if (pod_reply_active()) {
                fresh |= pod_reply_page(layout, relaid);
                shown = pod_page;
            }''')
