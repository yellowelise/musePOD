from pathlib import Path
from brands import with_brands
from dial import with_dial
src = Path.home() / 'musepod/sdk/esp32/simulator/src'
main = src/'main.c'
data = main.read_text()
if 'bridge.h' not in data:
    data = data.replace('int main(int argc,', '#include "bridge.h"\nint main(int argc,')
    data = data.replace('    if (headless || screenshot)', '    if (getenv("POD_STREAM")) return stream_pod();\n    if (headless || screenshot)')
if "pod_init()" not in data:
    data = data.replace('    sim_time_reset();', '    if (getenv("POD_STREAM") && pod_init()) return 1;\n    sim_time_reset();')
main.write_text(data)
(src/'bridge.h').write_bytes(Path('scripts/bridge.h').read_bytes())
(src/'sim_history.h').write_bytes(Path('scripts/sim_history.h').read_bytes())
(src/'pod_history.c').write_text('#define POD_SIMULATOR 1\n' + Path('scripts/pod_history.c').read_text())
board = src/'sim_board.c'
data = board.read_text().replace('M5Stack StopWatch Simulator','M5Stack TriviaPOD Simulator')
config = src.parent/'compat/sdkconfig.h'
config.write_text(config.read_text().replace('MUSE_GADGET_BLE_LIVE_CALL 1','MUSE_GADGET_BLE_LIVE_CALL 0'))
if 'talk_button = "yellow top-left"' in data:
    data = data.replace('talk_button = "yellow top-left"', 'talk_button = "blue top-right"').replace('speaker_button = "blue top-right"', 'speaker_button = "yellow top-left"')
# Keep the three hints just inside the ring on the 466 px TriviaPOD.
start = data.index('if (which && !strcmp(which, "stopwatch"))')
end = data.index('} else if', start)
profile = data[start:end]
for key, x, y in (('talk', 158, -130), ('speaker', -158, -130), ('power', -157, 131)):
    line = next(row for row in profile.splitlines() if f's_board.{key}_hint =' in row)
    profile = profile.replace(line, f'        s_board.{key}_hint = (muse_button_hint_t){{ LV_ALIGN_CENTER, {x}, {y} }};')
data = data[:start] + profile + data[end:]
board.write_text(data)

# Only the desktop target uses the personal portrait above reply text.
# Keep the production ESP32 UI source untouched.
ui = (src.parents[1]/'components/muse/muse_ui.c').read_text()
# Status, history, face and settings. Only the desktop profile has Status.
ui = ui.replace('CONFIG_MUSE_LATEST_REPLY', '1').replace('"latest_reply"', '"history"')
ui = ui.replace('s_status = lv_tileview_add_tile(s_tv, 1, 0, LV_DIR_HOR);',
                's_status = lv_tileview_add_tile(s_tv, 0, 0, LV_DIR_RIGHT);')
ui = ui.replace('active == s_status ? s_ndots - 3 : 0', 'active == s_status ? 0 : 1')
ui = ui.replace('scroll_x < face_x && scroll_x > lv_obj_get_x(s_status) - s_w',
                'scroll_x < lv_obj_get_x(s_status) + s_w')
ui = ui.replace('#define RIM_ICON_PX 32', '#define RIM_ICON_PX 28')
ui = ui.replace('#define RIM_ICON_BOX 36', '#define RIM_ICON_BOX 30')
# Mute has no native 28 px mask, so shrink its 32 px source to match volume-on.
ui = ui.replace('    muse_icon_set(lv_obj_get_child(box, 0), glyph, RIM_ICON_PX, color);',
                '''    lv_obj_t *img = lv_obj_get_child(box, 0);
    muse_icon_set(img, glyph, RIM_ICON_PX, color);
    lv_image_set_scale(img, glyph == MUSE_ICON_VOLUME_OFF ? 224 : 256);''')
# Keep at least 12 px between the reading column and the nearest hint.
ui = ui.replace('muse_board->rim_controls ? 13 * 16 / cw', 'muse_board->rim_controls ? 16 * 16 / cw')
ui = ui.replace('return s_face_bg_buf && !s_face_bg_reply;', 'return s_face_bg_buf != NULL;')
ui = '\n'.join(line for line in ui.split('\n') if not line.startswith('static bool s_face_bg_reply;'))
anchor = next((line for line in ui.splitlines() if 's_face_bg_reply = l != NULL;' in line), None)
if not anchor:
    raise RuntimeError('Unexpected SDK reply layout')
ui = ui.replace(anchor, '''    if (s_face_bg) {
        int edge = l ? l->px : s_w;
        if (l && edge > 2 * (l->top - l->y - 4)) edge = 2 * (l->top - l->y - 4);
        lv_image_set_scale(s_face_bg, edge > 0 ? 256 * edge / s_w : 1);
        lv_obj_align(s_face_bg, LV_ALIGN_CENTER, 0, l ? l->y : 0);
    }''')
ui = with_dial(with_brands(ui, src, simulator=True), src)
# SDL routes mouse events only to its own unwrapped callback. The browser
# instead feeds LVGL directly so a drag can continue across streamed frames.
ui = ui.replace('    dial_init();', '    if (getenv("POD_STREAM")) dial_init();')
ui += '\n' + Path('scripts/sim_dial.h').read_text()
(src/'pod_ui.c').write_text(ui)
cmake = src.parent/'CMakeLists.txt'
data = cmake.read_text()
if '"src/pod_ui.c"' not in data:
    data = data.replace('"${MUSE_COMPONENT_DIR}/muse_ui.c"', '"src/pod_ui.c"', 1)
if '"src/pod_history.c"' not in data:
    data = data.replace('"src/pod_ui.c"', '"src/pod_ui.c"\n    "src/pod_history.c"', 1)
    data = data.replace('list(REMOVE_ITEM caption_sources src/main.c',
                        'list(REMOVE_ITEM caption_sources src/main.c "src/pod_ui.c" "src/pod_history.c"')
cmake.write_text(data)
