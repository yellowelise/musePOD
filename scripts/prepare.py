from pathlib import Path
from brands import with_brands
from lua_build import CORE, install as install_lua
from dial import with_dial
from face import BOTTOM_X, BOTTOM_Y, TOP_X, TOP_Y, compact_home, face_layout
src = Path.home() / 'musepod/sdk/esp32/simulator/src'
lv_conf = src.parent / 'lv_conf.h'
lv_data = lv_conf.read_text()
if '#define LV_FONT_MONTSERRAT_36 1' not in lv_data:
    lv_conf.write_text(lv_data.replace('#define LV_FONT_MONTSERRAT_28 1',
                                       '#define LV_FONT_MONTSERRAT_28 1\n#define LV_FONT_MONTSERRAT_36 1'))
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
(src/'pod_history_page.h').write_bytes(Path('scripts/pod_history_page.h').read_bytes())
(src/'pod_history.c').write_text('#define POD_SIMULATOR 1\n' + Path('scripts/pod_history.c').read_text())
board = src/'sim_board.c'
data = board.read_text().replace('M5Stack StopWatch Simulator','M5Stack TriviaPOD Simulator')
config = src.parent/'compat/sdkconfig.h'
config.write_text(config.read_text().replace('MUSE_GADGET_BLE_LIVE_CALL 1','MUSE_GADGET_BLE_LIVE_CALL 0'))
if 'talk_button = "yellow top-left"' in data:
    data = data.replace('talk_button = "yellow top-left"', 'talk_button = "blue top-right"').replace('speaker_button = "blue top-right"', 'speaker_button = "yellow top-left"')
# Keep the physical button mapping in sync with the shell.
start = data.index('if (which && !strcmp(which, "stopwatch"))')
end = data.index('} else if', start)
profile = data[start:end]
if 's_board.rim_talk_blue' not in profile:
    profile = profile.replace('s_board.rim_controls = true;', 's_board.rim_controls = true;\n        s_board.rim_talk_blue = true;')
for key, x, y in (('talk', TOP_X, TOP_Y), ('speaker', -TOP_X, TOP_Y), ('power', -BOTTOM_X, BOTTOM_Y)):
    line = next(row for row in profile.splitlines() if f's_board.{key}_hint =' in row)
    profile = profile.replace(line, f'        s_board.{key}_hint = (muse_button_hint_t){{ LV_ALIGN_CENTER, {x}, {y} }};')
data = data[:start] + profile + data[end:]
board.write_text(data)

# Only the desktop target uses the personal portrait above reply text.
# Keep the production ESP32 UI source untouched.
component = src.parents[1]/'components/muse'
(src/'pod_home.c').write_text(compact_home((component/'muse_home.c').read_text()))
ui = face_layout((component/'muse_ui.c').read_text(), component)
# Status, history, face, apps and settings. Only the desktop profile has Status.
ui = ui.replace('CONFIG_MUSE_LATEST_REPLY', '1').replace('"latest_reply"', '"history"')
ui = ui.replace('s_status = lv_tileview_add_tile(s_tv, 1, 0, LV_DIR_HOR);',
                's_status = lv_tileview_add_tile(s_tv, 0, 0, LV_DIR_RIGHT);')
ui = ui.replace('active == s_status ? s_ndots - 3 : 0', 'active == s_status ? 0 : 1')
ui = ui.replace('scroll_x < face_x && scroll_x > lv_obj_get_x(s_status) - s_w',
                'scroll_x < lv_obj_get_x(s_status) + s_w')
ui = ui.replace('return s_face_bg_buf && !s_face_bg_reply;', 'return s_face_bg_buf != NULL;')
ui = '\n'.join(line for line in ui.split('\n') if not line.startswith('static bool s_face_bg_reply;'))
anchor = next((line for line in ui.splitlines() if 's_face_bg_reply = l != NULL;' in line), None)
if not anchor:
    raise RuntimeError('Unexpected SDK reply layout')
ui = ui.replace(anchor, '''    if (s_face_bg) {
        int edge = l ? l->px : s_w;
        if (l && edge > 2 * (l->top - l->y - 4)) edge = 2 * (l->top - l->y - 4);
        lv_image_set_scale(s_face_bg, edge > 0 ? 256 * edge / s_w : 1);
        lv_obj_align(s_face_bg, LV_ALIGN_CENTER, 0, l ? l->y : 14);
    }''')
ui = ui.replace('lv_obj_align(s_face_bg, LV_ALIGN_CENTER, 0, 0);',
                'lv_obj_align(s_face_bg, LV_ALIGN_CENTER, 0, 14);')
ui = with_dial(with_brands(ui, src, simulator=True), src)
# SDL routes mouse events only to its own unwrapped callback. The browser
# instead feeds LVGL directly so a drag can continue across streamed frames.
ui = ui.replace('    dial_init();', '    if (getenv("POD_STREAM")) dial_init();')
ui += '\n' + Path('scripts/sim_dial.h').read_text()
(src/'pod_ui.c').write_text(ui)
def copy_if_changed(path, text):
    if not path.exists() or path.read_text()!=text:
        path.write_text(text)

scripts = Path(__file__).resolve().parent
install_lua(src, scripts, copy_if_changed, True)
for name in ('sim_store.c','sim_store_io.h','pod_tone_api.h'):
    copy_if_changed(src/name,(scripts/name).read_text())
copy_if_changed(src/'store.cmake','''
find_package(OpenSSL REQUIRED COMPONENTS Crypto)
get_target_property(store_sources muse_simulator SOURCES)
get_target_property(store_includes muse_simulator INCLUDE_DIRECTORIES)
get_target_property(store_libs muse_simulator LINK_LIBRARIES)
add_executable(pod_store_simulator ${store_sources} src/sim_store.c
    '''+' '.join('src/pod_lua/'+f+'.c' for f in CORE)+''')
target_include_directories(pod_store_simulator PRIVATE ${store_includes})
target_compile_definitions(pod_store_simulator PRIVATE POD_LUA=1 POD_SIM_STORE=1 LUAI_MAXCCALLS=20
    $<TARGET_PROPERTY:muse_simulator,COMPILE_DEFINITIONS>)
target_link_libraries(pod_store_simulator PRIVATE ${store_libs} OpenSSL::Crypto)
''')
cmake = src.parent/'CMakeLists.txt'
data = cmake.read_text()
if '"src/pod_home.c"' not in data:
    data = data.replace('"${MUSE_COMPONENT_DIR}/muse_home.c"', '"src/pod_home.c"', 1)
if '"src/pod_ui.c"' not in data:
    data = data.replace('"${MUSE_COMPONENT_DIR}/muse_ui.c"', '"src/pod_ui.c"', 1)
if '"src/pod_history.c"' not in data:
    data = data.replace('"src/pod_ui.c"', '"src/pod_ui.c"\n    "src/pod_history.c"', 1)
    data = data.replace('list(REMOVE_ITEM caption_sources src/main.c',
                        'list(REMOVE_ITEM caption_sources src/main.c "src/pod_ui.c" "src/pod_history.c"')
if 'include(src/store.cmake)' not in data:
    data += '\ninclude(src/store.cmake)\n'
copy_if_changed(cmake,data)
