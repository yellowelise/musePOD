"""Prepare an isolated Windows console and the WSL simulator's local identity."""
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
HOME = Path(os.environ['LOCALAPPDATA'])/'musePOD'/'localhost'
ORIGIN = 'http://localhost:8766'


def prepare():
    if not HOME.exists():
        HOME.mkdir(parents=True)
        sid = subprocess.check_output(['whoami', '/user', '/fo', 'csv', '/nh'], text=True).strip().split(',')[-1].strip('"')
        subprocess.run(['icacls', HOME, '/inheritance:r', '/grant:r', f'*{sid}:(OI)(CI)F', '*S-1-5-18:(OI)(CI)F'], check=True)
    if not (HOME/'config.secret').exists():
        if any(HOME.iterdir()):
            raise RuntimeError('Directory non vuota. Ripristina la configurazione originale.')
        subprocess.run(['node', ROOT/'cloud/bootstrap.mjs', HOME, ORIGIN], check=True)


    device = json.loads((HOME/'device.secret').read_text())
    if device['origin'] != ORIGIN:
        raise RuntimeError('Profilo del simulatore non locale')
    # The Windows process retains the credential. Debian only needs the public MAC.
    subprocess.run(['wsl.exe','-d','Debian','--exec','python3','-c', """
from pathlib import Path
import os,sys
os.umask(0o077)
d=Path.home()/'.local/state/musepod/localhost'
d.mkdir(parents=True,exist_ok=True)
tmp=d/'device.tmp'
tmp.write_bytes(sys.stdin.buffer.read())
tmp.replace(d/'device.json')
"""], input=json.dumps({'origin':ORIGIN,'mac':device['mac']}).encode(), check=True)
    print('Console locale pronta', ORIGIN)


if __name__ == '__main__':
    prepare()
