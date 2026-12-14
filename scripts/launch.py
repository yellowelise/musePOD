import subprocess, time, urllib.request, webbrowser
from pathlib import Path
url = 'http://127.0.0.1:8765/'
def running():
    try:
        with urllib.request.urlopen(url,timeout=1) as r:
            return b'<title>musePOD' in r.read()
    except OSError:
        return False

if running():
    webbrowser.open(url)
else:
    server = subprocess.Popen(['wsl.exe','-d','Debian','--','python3','scripts/server.py'],cwd=Path(__file__).resolve().parents[1])
    try:
        for i in range(40):
            if running():
                print('Simulatore attivo. Premi Ctrl+C per uscire.',flush=True)
                webbrowser.open(url)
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
