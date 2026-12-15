from live import live
import cloud_client
import json, os, re, subprocess, threading, time
from motion import Player, KINDS, fit_avatar
from reader import Reader
from pathlib import Path
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer

binary = Path(__file__).resolve().with_name("muse_simulator")
lock = threading.Lock()
views = {}
port = int(os.environ.get("MUSEPOD_PORT","8765"))
origin = f"http://127.0.0.1:{port}"
allowed = re.compile(r"(face|caption|battery|usb|charging|wifi|link|paired|sdk_token|speaker|volume|level|asleep|stroke|tap|passkey|talk|brightness)=[^\x00-\x1f]{0,250}")
class View:
    def __init__(self):
        self.proc = self.shown = None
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
        if self.proc is None or self.proc.poll() is not None or 'reset' in commands:
            self.close()
            self.proc = subprocess.Popen([binary,'--headless'], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                    env=dict(os.environ,MUSE_SIM_BOARD='stopwatch',POD_STREAM='1',POD_HISTORY='1',POD_DIAL='1'))
            commands = ['sdk_token=1','paired=1','wifi=connected','link=online','face=idle','talk=button'] + commands
        proc, player = self.proc, self.player
        generation = headers.get('X-Muse-Generation')
        motion = headers.get('X-Muse-Motion')
        personal = headers.get('X-Muse-Avatar')=='personal'
        mode = headers.get('X-Muse-Chat', 'live' if personal else 'demo')
        brand = mode[3:] if mode.startswith('ai-') else 'muse'
        if re.fullmatch(r'[\w.:/~+-]{1,200}',brand):
            proc.stdin.write(f'brand={brand[:95]}\n'.encode())
        if mode == 'demo' and 'face=speaking' in commands:
            for command in commands:
                if command.startswith('caption=') and command[8:]:
                    self.reader.demo.append(dict(role='assistant', text=command[8:]))
                    self.reader.demo = self.reader.demo[-20:]
        size = headers.get('X-Muse-Size','75')
        size = int(size) if re.fullmatch(r'[5-9][0-9]|100',size) else 75
        avatar = live.avatars.get(headers.get('X-Muse-Theme'),live.avatars['dark'])
        image = None
        if (personal and live.service and avatar.owner and avatar.owner is live.service._routable()
                and (not generation or generation == avatar.generation)):
            image = player.frame(avatar, motion if motion in KINDS else 'still')
        else:
            player.close()
        msg = ''.join(c+'\n' for c in commands if c!='reset')
        proc.stdin.write(msg.encode())
        if image is not self.shown or (image is not None and size != self.size):
            if image is None:
                proc.stdin.write(b'avatar_face=none\n')
            else:
                if len(image)!=466*466*3: raise ValueError('Invalid RGB frame')
                proc.stdin.write(b'pod_rgb\n')
                proc.stdin.write(fit_avatar(image, size))
        proc.stdin.write(b'\n')
        proc.stdin.flush()
        meta = proc.stdout.readline(80)
        if not re.fullmatch(rb'\d{1,3} [01] \d+ (pod|main) \d+ \d+\n', meta):
            self.close()
            raise RuntimeError('Stato del quadrante non valido')
        volume, speaker, ticket, chat, count, position = meta.decode().split()
        body = proc.stdout.read(466*466*4)
        self.shown = image
        self.size = size
        if len(body)!=466*466*4:
            raise RuntimeError('Simulatore interrotto')
        self.reader.poll(proc.stdin, (int(ticket), chat, int(count), int(position)), live, mode)
        return body, player.kind, (f'{chat} {count} {position}' if int(ticket) else ''), f'{volume} {speaker}'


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
        if self.headers.get('Origin')!=origin or self.headers.get('Host')!=f'127.0.0.1:{port}':
            return self.send_error(403)
        try:
            n=int(self.headers['Content-Length'])
            if self.path.startswith('/muse/'):
                action=self.path[6:]
                if not 0<=n<=(2000000 if action=='voice' else 6000): raise ValueError
                body=self.rfile.read(n)
                result=cloud_client.handle(action[6:],body) if action.startswith('cloud/') else live.request(action,body)
                if action=='status': result['bluez_supported']=True
                data=json.dumps(result).encode()
                self.send_response(200)
                self.send_header('Content-Type','application/json')
                self.send_header('Content-Length',str(len(data)))
                self.end_headers()
                self.wfile.write(data)
                return
            if self.path!='/frame' or not 0<n<=4096: raise ValueError
            commands=json.loads(self.rfile.read(n))
            if not isinstance(commands,list) or not all(c=='reset' or allowed.fullmatch(c) for c in commands): raise ValueError
        except (ValueError,TypeError):
            return self.send_error(400)
        data, kind, reader, audio=frame(commands,self.headers)
        self.send_response(200)
        self.send_header('X-Muse-Motion',kind)
        self.send_header('X-Muse-Audio',audio)
        if reader: self.send_header('X-Muse-Reader',reader)
        self.send_header('Content-Type','application/octet-stream')
        self.send_header('Content-Length',str(len(data)))
        self.end_headers()
        self.wfile.write(data)

os.chdir(Path(__file__).resolve().parents[1]/'web')
server=ThreadingHTTPServer(('127.0.0.1',port),Handler)
print(origin,flush=True)
server.serve_forever()
