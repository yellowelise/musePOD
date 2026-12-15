"""Apply the dial only to our generated UI, leaving the SDK source intact."""
from pathlib import Path


def with_dial(ui, folder):
    header = folder / 'pod_dial.h'
    source = Path(__file__).with_name('pod_dial.h').read_bytes()
    if not header.exists() or header.read_bytes() != source:
        header.write_bytes(source)
    for before, after in (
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
