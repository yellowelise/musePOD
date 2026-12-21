from pathlib import Path
import subprocess,sys,json,hashlib
repo=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(repo/'scripts'))
from lua_build import CORE
out=repo/'.tools/shop'
folder=Path.home()/'musepod/sdk/esp32/components/muse'
subprocess.run(['cc','-Os','-DLUAI_MAXCCALLS=20','-I',repo/'scripts','-I',folder,
                repo/'store/test.c',*[folder/'pod_lua'/(k+'.c') for k in CORE],
                '-lm','-o',out.parent/'test-store'],check=True)
items=json.loads((out/'v1/catalog.json').read_text())
for item in items:
    data=(out/item['url']).read_bytes()
    assert len(data)==item['size'] and hashlib.sha256(data).hexdigest()==item['sha256']
subprocess.run([out.parent/'test-store',out/'v1/catalog2.pod',out/'v1/illustrated2.pod',
                *[out/item['url'] for item in items]],check=True,timeout=45)
