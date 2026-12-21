"""Publish a verified USB bundle and keep the last different build selectable."""
from pathlib import Path
import hashlib
import json
import re
import shutil
import subprocess
import sys
import tempfile

BOARD = 'muse-m5stack-triviapod'
PREVIOUS = BOARD + '-previous'
LEGACY = BOARD + '-legacy'
ROOT = Path(__file__).resolve().parents[1]
OFFSETS = [0, 65536, 118784, 131072]


def read(path):
    return json.loads(path.read_text(encoding='utf-8'))


def write(path, data):
    tmp = path.with_suffix('.tmp')
    tmp.write_text(json.dumps(data, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')
    tmp.replace(path)


def inspect(folder, legacy=False):
    manifest = read(folder/'manifest.json')
    build, = manifest['builds']
    if (build['chipFamily'] != 'ESP32-S3' or manifest.get('new_install_prompt_erase') is not True
            or [p['offset'] for p in build['parts']] != OFFSETS):
        raise ValueError('Unexpected TriviaPOD layout')
    for part in build['parts']:
        name = part['path']
        if not re.fullmatch(r'[0-9a-f]{16}-[a-zA-Z0-9_\-]+\.bin', name):
            raise ValueError('Unexpected part name')
        buf = (folder/name).read_bytes()
        digest = hashlib.sha256(buf).hexdigest()
        if not buf or not name.startswith(digest[:16]) or part.get('sha256',digest if legacy else None) != digest:
            raise ValueError('Damaged firmware part: '+name)
        if re.search(rb'mgst_[A-Za-z0-9_-]{43}',buf):
            raise ValueError('SDK token in firmware')
        part['sha256'] = digest
    return manifest


def publish(folder, out, sdk, version):
    current = out/'firmware'/BOARD
    previous = out/'firmware'/PREVIOUS
    current.mkdir(parents=True,exist_ok=True)
    ready = inspect(folder,legacy=True)
    ready.update(sdk=sdk,musepod=version)
    if (current/'manifest.json').exists():
        old = inspect(current,legacy=True)
        if old['builds'] != ready['builds']:
            old.setdefault('sdk',read(out/'build.json')['commit'])
            old.setdefault('musepod','legacy')
            # Keep the pre-versioned local build even after further updates.
            dest = out/'firmware'/LEGACY if old['musepod']=='legacy' else previous
            dest.mkdir(exist_ok=True)
            if (previous/'manifest.json').exists() and read(previous/'manifest.json').get('musepod')=='legacy':
                legacy = out/'firmware'/LEGACY
                legacy.mkdir(exist_ok=True)
                copy_bundle(previous,legacy,inspect(previous))
            copy_bundle(current, dest, old)
    copy_bundle(folder,current,ready)
    boards = []
    for key in (BOARD,PREVIOUS,LEGACY):
        path = out/'firmware'/key
        if not (path/'manifest.json').exists(): continue
        data = inspect(path)
        name = ('Attuale' if key==BOARD else 'Ripristina precedente')+' · TriviaPOD · musePOD '+data['musepod']+' · SDK '+data['sdk'][:8]
        boards.append(dict(board=key,name=name,usb=['303a:1001']))
    write(out/'boards.json',boards)
    write(out/'build.json',dict(commit=sdk,musepod=version))


def copy_bundle(src, dest, manifest):
    for part in manifest['builds'][0]['parts']:
        name = part['path']
        shutil.copyfile(src/name,dest/name)
    write(dest/'manifest.json',manifest)
    inspect(dest)


def package():
    repo = Path.home()/'musepod/sdk'
    flasher = repo/'web-flasher'
    build = repo/'esp32/build-muse-m5stack-triviapod'
    out = ROOT/'web/install'
    sdk = subprocess.check_output(['git','-C',repo,'rev-parse','HEAD'],text=True).strip()
    app_hash = hashlib.sha256((build/'muse-gadget.bin').read_bytes()).hexdigest()
    version = (ROOT/'VERSION').read_text().strip()+'+'+app_hash[:8]
    page = (flasher/'page.js').read_text()
    anchor = '.then((r) => r.json()).catch(() => null);'
    pos = page.index(anchor,page.index('const loaded = await fetch(manifestPath'))
    page = page[:pos]+'.then(r => r.json()).then(data => verifyParts(data, manifestPath)).catch(() => null);'+page[pos+len(anchor):]
    page += '\n'+(ROOT/'scripts/verify-install.js').read_text()
    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run([sys.executable,flasher/'make_manifest.py',build,tmp,'Muse Gadget - M5Stack TriviaPOD'],check=True)
        publish(Path(tmp),out,sdk,version)
    shutil.copytree(flasher/'vendor/esp-web-tools',out/'vendor/esp-web-tools',dirs_exist_ok=True)
    shutil.copyfile(repo/'LICENSE',out/'LICENSE')
    shutil.copyfile(ROOT/'scripts/lua/LICENSE.txt',out/'LICENSE-Lua.txt')
    for js in flasher.glob('*.js'):
        if js.name!='page.js': shutil.copyfile(js,out/js.name)
    (out/'page.js').write_text(page)
    html = (flasher/'index.html').read_text()
    (out/'index.html').write_text(html.replace('<select id="board"></select>',
        '<select id="board"></select><p class="note">Scegli una versione musePOD. Il ripristino non include il firmware di fabbrica. Per mantenere i dati lascia disattivata la cancellazione completa.</p>'))
    print('Verified',version,'SDK',sdk)


if __name__=='__main__':
    package()
