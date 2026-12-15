"""Install the TriviaPOD reader in the build tree. Keep upstream and SDL UI intact."""
from pathlib import Path
from brands import with_brands
from dial import with_dial
from face import compact_home, face_layout

root = Path.home() / 'musepod/sdk/esp32/components/muse'
source = Path(__file__).parent


def write(path, data):
    if not path.exists() or path.read_text() != data:
        path.write_text(data)


def insert(file, original, replacement):
    path = root / file
    data = path.read_text()
    if replacement in data:
        return
    if data.count(original) != 1:
        raise RuntimeError(f'Unexpected SDK in {path}')
    write(path, data.replace(original, replacement))


# Reuse the optional leftmost reading tile, including the SDK's sleep, page
# dots and swipe handling. Do not enable the single-reply storage backend.
ui = face_layout((root / 'muse_ui.c').read_text())
if ui.count('muse_latest_reply_build(') != 1 or 'muse_latest_reply_tick();' not in ui:
    raise RuntimeError('Unexpected SDK reading tile')
ui = ui.replace('CONFIG_MUSE_LATEST_REPLY', '1').replace('"latest_reply"', '"history"')
write(root / 'pod_history_ui.c', with_dial(with_brands(ui, root), root))
write(root / 'pod_home.c', compact_home((root / 'muse_home.c').read_text()))
insert('CMakeLists.txt', '        list(APPEND srcs "muse_home.c" "muse_type.c" "muse_touch.c"',
       '''        if(CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD AND CONFIG_HOMEHUB_DAEMON_REQUESTS AND CONFIG_MUSE_HATCH)
            list(APPEND srcs "pod_home.c")
        else()
            list(APPEND srcs "muse_home.c")
        endif()
        list(APPEND srcs "muse_type.c" "muse_touch.c"''')
write(root / 'pod_history.c', (source / 'pod_history.c').read_text())
write(root / 'pod_history_page.h', (source / 'pod_history_page.h').read_text())
write(root / '../../main/pod_cloud.c', (source / 'pod_cloud.c').read_text())
insert('../../main/CMakeLists.txt', '    list(APPEND GADGET_SRCS "muse_glue.c")', '''    list(APPEND GADGET_SRCS "muse_glue.c")
    if(CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD AND CONFIG_HOMEHUB_DAEMON_REQUESTS AND CONFIG_MUSE_HATCH)
        list(APPEND GADGET_SRCS "pod_cloud.c")
    endif()''')
insert('muse_input.c','        muse_hatch_text_turn(s_chat);   /* frees it */', '''#if CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD && CONFIG_HOMEHUB_DAEMON_REQUESTS && CONFIG_MUSE_HATCH
        extern void pod_cloud_text(char *text);
        pod_cloud_text(s_chat);
#else
        muse_hatch_text_turn(s_chat);   /* frees it */
#endif''')
insert('muse_input.c','            if (line && whole && muse_local_press_console(line)) {', '''#if CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD && CONFIG_HOMEHUB_DAEMON_REQUESTS && CONFIG_MUSE_HATCH
            extern bool pod_cloud_wired(const char *line);
            if (line && whole && pod_cloud_wired(line)) {
                /* The physical USB connection is the only provisioning path. */
            } else
#endif
            if (line && whole && muse_local_press_console(line)) {''')
insert('CMakeLists.txt', '        list(APPEND srcs "muse_ui.c")', '''        if(CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD AND CONFIG_HOMEHUB_DAEMON_REQUESTS AND CONFIG_MUSE_HATCH)
            list(APPEND srcs "pod_history_ui.c" "pod_history.c")
        else()
            list(APPEND srcs "muse_ui.c")
        endif()''')
if 'pod_history_forget();' not in (root / 'muse_app.c').read_text():
    insert('muse_app.c', 'void muse_account_forget(void)\n{', '''void muse_account_forget(void)
{
#if CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD && CONFIG_HOMEHUB_DAEMON_REQUESTS && CONFIG_MUSE_HATCH
    extern void pod_history_forget(void);
    pod_history_forget();
#endif''')
insert('muse_app.c','    pod_history_forget();','''    pod_history_forget();
    extern void pod_cloud_forget(void);
    pod_cloud_forget();''')
