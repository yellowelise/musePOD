"""Apply the dial only to our generated UI, leaving the SDK source intact."""
from pathlib import Path


def with_dial(ui, folder):
    for name in ('pod_selector.h','pod_models.h','pod_games.h','pod_arcade.h','pod_art.h','pod_round.h','pod_round_art.h',
                 'pod_adventure.h','pod_landscape.h','pod_covers.h','pod_sprites.h'):
        path = folder / name
        data = Path(__file__).with_name(name).read_bytes()
        if not path.exists() or path.read_bytes() != data:
            path.write_bytes(data)
    header = folder / 'pod_dial.h'
    source = Path(__file__).with_name('pod_dial.h').read_bytes()
    if not header.exists() or header.read_bytes() != source:
        header.write_bytes(source)
    for before, after in (
        ('static lv_obj_t *s_settings;', 'static lv_obj_t *s_apps, *s_settings;'),
        ('#define PAGE_DOTS 4', '#define PAGE_DOTS 5'),
        ('s_settings = lv_tileview_add_tile(s_tv, s_home ? 3 : 2, 0, LV_DIR_LEFT);',
         '''s_apps = lv_tileview_add_tile(s_tv, s_home ? 3 : 2, 0, LV_DIR_HOR);
        s_settings = lv_tileview_add_tile(s_tv, s_home ? 4 : 3, 0, LV_DIR_LEFT);'''),
        ('latest + (s_home ? 3 : 2)', 'latest + (s_home ? 4 : 3)'),
        ('active == s_face ? s_ndots - 2', 'active == s_apps ? s_ndots - 2 : active == s_face ? s_ndots - 3'),
        ('(locked ? 8 : 0) + (bench ? 16 : 0)', '(locked ? 16 : 0) + (bench ? 32 : 0)'),
        ('muse_settings_ui_tick(scroll_x > face_x);', 'muse_settings_ui_tick(scroll_x > lv_obj_get_x(s_apps));'),
        ('} else if (lv_tileview_get_tile_active(s_tv) != s_settings) {',
         '''} else if (lv_tileview_get_tile_active(s_tv) == s_apps) {
        snprintf(buf, n, "apps");
    } else if (lv_tileview_get_tile_active(s_tv) != s_settings) {'''),
        ('s_shown_page = shown;', '''s_shown_page = shown;
#ifdef ESP_PLATFORM
            ESP_LOGI(TAG, "POD page %d/%d", dot + 1, s_ndots);
#endif'''),
        ('esp_err_t muse_ui_start(void)', '#include "pod_dial.h"\nesp_err_t muse_ui_start(void)'),
        ('    build_overlays();', '    build_overlays();\n    dial_init();'),
        # Allow the SDK volume indicator on the newer home screen too.
        ('if (!muse_board->touch || !muse_board->audio_init || s_home) {',
         'if (!muse_board->touch || !muse_board->audio_init) {'),
    ):
        if ui.count(before) != 1:
            raise RuntimeError('Unexpected SDK dial layout')
        ui = ui.replace(before, after)
    return ui
