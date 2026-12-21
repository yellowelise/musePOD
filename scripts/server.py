from live import live
import cloud_client
import json, os, re, subprocess, threading, time
import platform
from motion import Player, KINDS, fit_avatar
from reader import Reader
from pathlib import Path
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer

binary = Path(__file__).resolve().with_name("muse_simulator")
classic_binary = binary.with_suffix('.arcade')
sim_state = Path(os.environ.get('MUSEPOD_SIM_STATE', Path.home()/'.local/state/musepod/simulator')).resolve()
sim_state.mkdir(mode=0o700,parents=True,exist_ok=True)
lock = threading.Lock()
views = {}
port = int(os.environ.get("MUSEPOD_PORT","8765"))
origin = f"http://127.0.0.1:{port}"
loopback_hosts = {f"127.0.0.1:{port}", f"localhost:{port}"}
allowed = re.compile(r"(face|caption|battery|usb|charging|wifi|link|paired|sdk_token|speaker|volume|level|asleep|stroke|tap|passkey|talk|brightness)=[^\x00-\x1f]{0,250}"
                     r"|reply=[^\x00]{1,65536}"
                     r"|models=(?:demo|saved|error|list \d{1,3} [01]|[a-zA-Z0-9._:/~+-]{1,223}\|[^|\x00-\x1f]{1,100}\|[^|\x00-\x1f]{0,70})"
                     r"|tilt=-?(?:100|[0-9]{1,2}),-?(?:100|[0-9]{1,2})")
class View:
    def __init__(self):
        self.proc = self.shown = None
        self.build = None
        self.size = None
        self.player = Player()
        self.reader = Reader()
        self.last = time.monotonic()

    def close(self):
        self.player.close()
        self.reader.close()
        self.reader.demo.clear()
        if self.proc and self.proc.poll() is None:
            self.proc.stdin.close()
            try: self.proc.wait(timeout=2)
            except subprocess.TimeoutExpired:
                self.proc.kill()
                self.proc.wait()
        self.shown = self.proc = None

    def render(self, commands, headers):
        # simulator.sh atomically replaces the renderer. Existing tabs otherwise
        # keep streaming the old executable as long as they remain open.
        renderer = classic_binary if headers.get('X-Pod-Classic')=='1' else binary
        info = renderer.stat()
        build = (renderer, info.st_ino, info.st_mtime_ns, info.st_size)
        if self.proc is None or self.proc.poll() is not None or 'reset' in commands or self.build != build:
            self.close()
            self.proc = subprocess.Popen([renderer,'--headless'], cwd=sim_state, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                    env=dict(os.environ,MUSE_SIM_BOARD='stopwatch',POD_STREAM='1',POD_HISTORY='1',POD_DIAL='1',POD_ARCADE='1',POD_MODELS='1'))
            self.build = build
            commands = ['sdk_token=1','paired=1','wifi=connected','link=online','face=idle','talk=button'] + commands
        proc, player = self.proc, self.player
        generation = headers.get('X-Muse-Generation')
        motion = headers.get('X-Muse-Motion')
        personal = headers.get('X-Muse-Avatar')=='personal'
        mode = headers.get('X-Muse-Chat', 'live' if personal else 'demo')
        brand = mode[3:] if mode.startswith('ai-') else 'muse'
        if re.fullmatch(r'[a-zA-Z0-9._:/~+-]{1,223}',brand):
            proc.stdin.write(f'brand={brand}\n'.encode())
        size = headers.get('X-Muse-Size','75')
        size = int(size) if re.fullmatch(r'[5-9][0-9]|100',size) else 75
        avatar = live.avatars.get(headers.get('X-Muse-Theme'),live.avatars['dark'])
        image = None
        if (personal and live.service and avatar.owner and avatar.owner is live.service._routable()
                and (not generation or generation == avatar.generation)):
            image = player.frame(avatar, motion if motion in KINDS else 'still')
        else:
            player.close()
        for command in commands:
            if command.startswith('reply='):
                text = command[6:]
                if mode == 'demo':
                    self.reader.demo.append(dict(role='assistant', text=text))
                    self.reader.demo = self.reader.demo[-20:]
                payload = text.encode()
                proc.stdin.write(f'pod_reply {len(payload)}\n'.encode() + payload)
            elif command != 'reset':
                proc.stdin.write((command+'\n').encode())
        if image is not self.shown or (image is not None and size != self.size):
            if image is None:
                proc.stdin.write(b'avatar_face=none\n')
            else:
                if len(image)!=466*466*3: raise ValueError('Invalid RGB frame')
                proc.stdin.write(b'pod_rgb\n')
                proc.stdin.write(fit_avatar(image, size))
        proc.stdin.write(b'\n')
        proc.stdin.flush()
        meta = proc.stdout.readline(320)
        if not re.fullmatch(rb'\d{1,3} [01] \d{1,2} [a-zA-Z0-9?._:/~+-]{1,223} [01] \d+ (pod|main) \d+ \d+\n', meta):
            self.close()
            raise RuntimeError('Stato del quadrante non valido')
        volume, speaker, page, event, replying, ticket, chat, count, position = meta.decode().split()
        body = proc.stdout.read(466*466*4)
        self.shown = image
        self.size = size
        if len(body)!=466*466*4:
            raise RuntimeError('Simulatore interrotto')
        self.reader.poll(proc.stdin, (int(ticket), chat, int(count), int(position)), live, mode)
        return body, player.kind, (f'{chat} {count} {position}' if int(ticket) else ''), f'{volume} {speaker}', page, event, replying


def frame(commands, headers):
    key = headers.get('X-Muse-View', '')
    if not re.fullmatch('[a-f0-9-]{1,36}',key): key = 'default'
    with lock:
        now = time.monotonic()
        for old in list(views):
            if now-views[old].last > 90:
                views.pop(old).close()
        view = views.pop(key,None) or View()
        if len(views) >= 4:
            views.pop(next(iter(views))).close()
        views[key] = view
        view.last = now
        return view.render(commands,headers)

class Handler(SimpleHTTPRequestHandler):
    def do_GET(self):
        if cloud_client.LOCAL and self.path.split('?')[0] in ('/', '/index.html'):
            html = Path('index.html').read_text(encoding='utf-8')
            body = html.replace('https://pod.pubblica.app/#usb','http://localhost:8766/diretto').replace(
                'Associa un POD fisico via USB','Configura il POD autonomo via USB').replace(
                'https://pod.pubblica.app/', 'http://localhost:8766/').replace(
                'Console POD ↗', 'Console locale ↗').replace('Simulatore TriviaPOD','Simulatore · Console locale').encode()
            self.send_response(200)
            self.send_header('Content-Type','text/html; charset=utf-8')
            self.send_header('Content-Length',str(len(body)))
            self.end_headers()
            self.wfile.write(body)
            return
        super().do_GET()

    def translate_path(self,path):
        # Share the console's local Select2 assets without exposing the backend.
        if path in ('/search/jquery.slim.min.js','/search/select2.min.js','/search/select2.min.css',
                    '/search/picker.js','/search/picker.css'):
            return str(binary.parents[1]/'cloud'/'public'/path[1:])
        return super().translate_path(path)

    def log_request(self,code='-',size='-'):
        if code != 200: super().log_request(code,size)
    def end_headers(self):
        self.send_header('Cache-Control','no-store')
        super().end_headers()
    def do_POST(self):
        host = self.headers.get('Host')
        if host not in loopback_hosts or self.headers.get('Origin') != f'http://{host}':
            return self.send_error(403)
        try:
            n=int(self.headers['Content-Length'])
            if self.path.startswith('/muse/'):
                action=self.path[6:]
                if not 0<=n<=(2000000 if action in ('voice','cloud/voice') else 6000): raise ValueError
                body=self.rfile.read(n)
                if action=='diagnostics':
                    # Allowlist only coarse health flags. Never export identity, tokens or logs.
                    state=live.status()
                    result=dict(wsl='microsoft' in platform.release().lower(),
                                renderer=os.access(binary,os.X_OK),
                                ble='bluez' if state.get('bluez') else
                                    'windows' if (binary.parents[1]/'.tools/ble/Scripts/python.exe').is_file() else 'missing',
                                muse=state['state'],phase=state.get('phase'))
                elif action=='cloud/voice':
                    if not 8000<=n<=960000 or n%2: raise ValueError
                    result=cloud_client.call('voice',dict(pcm=body,model=self.headers.get('X-Pod-Model',''),
                                                         requestId=self.headers.get('X-Pod-Request','')))
                else:
                    result=cloud_client.handle(action[6:],body) if action.startswith('cloud/') else live.request(action,body)
                if action=='status': result['bluez_supported']=True
                data=json.dumps(result).encode()
                self.send_response(200)
                self.send_header('Content-Type','application/json')
                self.send_header('Content-Length',str(len(data)))
                self.end_headers()
                self.wfile.write(data)
                return
            if self.path!='/frame' or not 0<n<=65536: raise ValueError
            commands=json.loads(self.rfile.read(n))
            if not isinstance(commands,list) or not all(c in ('reset','arcade=open','arcade=close') or allowed.fullmatch(c) for c in commands): raise ValueError
        except (ValueError,TypeError):
            return self.send_error(400)
        data, kind, reader, audio, page, event, replying=frame(commands,self.headers)
        self.send_response(200)
        self.send_header('X-Pod-Reply',replying)
        self.send_header('X-Muse-Motion',kind)
        self.send_header('X-Muse-Audio',audio)
        self.send_header('X-Pod-Page',page)
        if event!='-': self.send_header('X-Pod-Models',event)
        if reader: self.send_header('X-Muse-Reader',reader)
        self.send_header('Content-Type','application/octet-stream')
        self.send_header('Content-Length',str(len(data)))
        self.end_headers()
        try:
            self.wfile.write(data)
        except (BrokenPipeError, ConnectionResetError):
            pass  # The tab closed while SDL was rendering.

os.chdir(Path(__file__).resolve().parents[1]/'web')
server=ThreadingHTTPServer(('127.0.0.1',port),Handler)
print(origin,flush=True)
server.serve_forever()
