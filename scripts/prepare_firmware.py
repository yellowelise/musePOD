"""Install the TriviaPOD reader in the build tree. Keep upstream and SDL UI intact."""
from pathlib import Path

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
ui = (root / 'muse_ui.c').read_text()
if ui.count('muse_latest_reply_build(') != 1 or 'muse_latest_reply_tick();' not in ui:
    raise RuntimeError('Unexpected SDK reading tile')
ui = ui.replace('CONFIG_MUSE_LATEST_REPLY', '1').replace('"latest_reply"', '"history"')
write(root / 'pod_history_ui.c', ui)
write(root / 'pod_history.c', (source / 'pod_history.c').read_text())
write(root / 'pod_history_page.h', (source / 'pod_history_page.h').read_text())
insert('CMakeLists.txt', '        list(APPEND srcs "muse_ui.c")', '''        if(CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD AND CONFIG_HOMEHUB_DAEMON_REQUESTS AND CONFIG_MUSE_HATCH)
            list(APPEND srcs "pod_history_ui.c" "pod_history.c")
        else()
            list(APPEND srcs "muse_ui.c")
        endif()''')
insert('muse_app.c', 'void muse_account_forget(void)\n{', '''void muse_account_forget(void)
{
#if CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD && CONFIG_HOMEHUB_DAEMON_REQUESTS && CONFIG_MUSE_HATCH
    extern void pod_history_forget(void);
    pod_history_forget();
#endif''')
