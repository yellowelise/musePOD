"""Exercise the hardware tile with LVGL/SDL and a synthetic Link, offline."""
import json
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

root = Path.home() / 'musepod'
esp = root / 'sdk/esp32'
sim = root / 'sim'
scripts = Path(__file__).resolve().parent
(scripts.parent / '.tools').mkdir(exist_ok=True)
sys.path.insert(0, str(esp / 'tests'))
from host_cjson import cjson_dir

os.chdir(sim)
db = json.loads(Path('compile_commands.json').read_text())
cc = shlex.split(next(e['command'] for e in db if 'muse_simulator.dir/src/main.c.o' in e['command']))
cc = cc[:cc.index('-o')]
link = shlex.split(subprocess.check_output(['ninja', '-t', 'commands', 'muse_simulator'],
                                         text=True).splitlines()[-1])
objects = [x for x in link if x.endswith('.o') and not x.endswith(('/main.c.o', '/pod_ui.c.o', '/pod_history.c.o'))]
libs = [x for x in link if x.endswith('.a') or x in ('-lm', '-pthread')]
test = (esp / 'simulator/tests/latest_reply_harness.c').read_text()
pointer = test[test.index('static lv_point_t pointer;'):test.index('static void open_latest')]
screen = test[test.index('static void screenshot'):test.index('static char concurrent_text')]
# The tools are on LVGL's top layer, outside the active screen snapshot.
screen = screen.replace('lv_screen_active()', '(deck.page==CHANNEL ? deck.root : lv_screen_active())')
with tempfile.TemporaryDirectory() as d:
    tmp = Path(d)
    subprocess.run(['cc','-std=gnu11','-Wall','-Werror',scripts/'test-archive.c','-o',tmp/'archive'],check=True)
    subprocess.run([tmp/'archive'],cwd=d,check=True)
    (tmp / 'esp_attr.h').write_text('#define EXT_RAM_BSS_ATTR\n')
    (tmp / 'test.c').write_text('''#undef NDEBUG
#include <assert.h>
#include "sim_board.h"
#include "sim_platform.h"
#include "sim_services.h"
#include "muse_home_ui.h"
#undef MUSE_HOME_UI
#define MUSE_HOME_UI 0
#include "pod_history_ui.c"
''' + pointer + screen + (scripts / 'test-pod-history.c').read_text())
    cj = cjson_dir()
    exe = tmp / 'test'
    cc.insert(1, '-I'+str(cj))
    subprocess.run([*cc, '-O1', '-Wno-deprecated-declarations', '-I'+d, '-DPOD_DIRECT=1','-I'+str(scripts),
                    tmp / 'test.c', scripts / 'pod_history.c', cj / 'cJSON.c',
                    *objects, *libs, '-o', exe], check=True)
    subprocess.run([exe, scripts.parent / '.tools/pod-chat.ppm'], check=True,
                   env=dict(os.environ, SDL_VIDEODRIVER='dummy', MUSE_SIM_BOARD='stopwatch'))
