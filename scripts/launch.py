import os, subprocess, time, urllib.request, webbrowser
from pathlib import Path
url = 'http://127.0.0.1:8765/'
root = Path(__file__).resolve().parents[1]
console = 'http://localhost:8766/'
local = (Path(os.environ.get('LOCALAPPDATA',Path.home()))/'musePOD/localhost/config.secret').is_file()
if local:
    def available():
        try:
            with urllib.request.urlopen(console+'health',timeout=1) as r:
                return b'"local":true' in r.read()
        except OSError:
            return False
    if not available():
        backend = subprocess.Popen(['node','cloud/localhost.mjs'],cwd=root)
        for i in range(32):
            if available(): break
            if backend.poll() is not None: break
            time.sleep(.25)
        if not available():
            raise SystemExit('Console locale non raggiungibile. Controlla Node.js e la porta 8766.')

def running():
    try:
        with urllib.request.urlopen(url,timeout=1) as r:
            body=r.read()
            if local and b'<title>musePOD' in body and console.encode() not in body:
                raise SystemExit('Chiudi la versione online del simulatore e riavvia musePOD.')
            return b'<title>musePOD' in body
    except OSError:
        return False

def show():
    webbrowser.open(url+('#muse' if local else ''))
    if local: webbrowser.open(console+'diretto')

if running():
    show()
else:
    env = ['env','MUSEPOD_LOCAL=1'] if local else []
    server = subprocess.Popen(['wsl.exe','-d','Debian','--',*env,'python3','scripts/server.py'],cwd=root)
    try:
        for i in range(40):
            if running():
                print('Simulatore attivo. Premi Ctrl+C per uscire.',flush=True)
                show()
                server.wait()
                break
            if server.poll() is not None:
                raise SystemExit('Avvio non riuscito. Controlla Debian WSL e la porta 8765.')
            time.sleep(.25)
        else:
            raise SystemExit('Il simulatore non risponde.')
    except KeyboardInterrupt:
        pass
    finally:
        if server.poll() is None: server.terminate()
