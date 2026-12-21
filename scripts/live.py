"""Muse chat over the SDK Link. No host command executor or local command socket."""
import asyncio, json, os, subprocess, sys, threading, time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'sdk/linux/src'))
sys.path.insert(0,str(Path.home()/'musepod/chat/lib'/f'python{sys.version_info.major}.{sys.version_info.minor}'/'site-packages'))
os.environ['MUSEGADGET_STATE_DIR']=str(Path.home()/'.local/state/musepod')
import certifi
os.environ['SSL_CERT_FILE']=certifi.where()
os.environ['SSL_CERT_DIR']=str(Path.home()/'musepod/empty-ca-dir')
from musegadget import config, identity, pair, service
from musegadget.ble_framing import CHUNK_STAGGER_S
from avatar import Avatar
from motion import Presence, TurnUpdates
from chat_history import pod_session, read_history

class NoCommands:
    def specs(self,**kwargs): return {}
    def run(self,*args): return {'ok':False,'error':'Commands disabled'}

class BleServer:
    def __init__(self,name,on_write,on_disconnect):
        self.write=on_write
        self.lost=on_disconnect
        self.size=163
        self.process=None
        self.done=threading.Event()
    def mtu(self): return self.size
    def send_packets(self,packets):
        for packet in packets:
            if self.done.is_set(): return
            self.process.stdin.write(packet.hex()+'\n')
            self.process.stdin.flush()
            if packet.startswith(b'error_'): live.note='Abbinamento rifiutato. Controlla il token e riprova.'
            time.sleep(CHUNK_STAGGER_S)
    def disconnect(self,delay):
        threading.Timer(delay,self.stop).start()
    def stop(self):
        if not self.done.is_set():
            self.done.set()
            if self.process and self.process.poll() is None: self.process.stdin.close()
    def run(self):
        live.radio=self
        live.deadline=time.monotonic()+180
        with subprocess.Popen(['.tools/ble/Scripts/python.exe','scripts/windows_ble.py'],cwd=ROOT,
                              stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True) as self.process:
            for line in self.process.stdout:
                if self.done.is_set(): break
                fields=line.split()
                if fields[:1]==['status']:
                    if fields[1] not in ('2','4'): break
                    live.phase='broadcast' if fields[1:3]==['2','2'] else 'partial'
                    live.note='In Muse apri Settings → Devices → Add Device. Windows può mostrare il nome del PC al posto di '+live.name+'.'
                    if live.phase=='partial': live.note='Windows segnala una trasmissione BLE incompleta.'
                elif fields[:1]==['clients']:
                    if fields[1]=='0':
                        self.lost()
                        live.phase='broadcast'
                        live.note='Telefono scollegato. Riprova da Add Device in Muse.'
                    elif fields[1]=='1':
                        live.phase='phone'
                        live.note='Telefono connesso. Conferma nell’app Muse.'
                    else: break
                elif fields[:1]==['rx'] and len(fields)==3:
                    self.size=int(fields[1])
                    self.write(bytes.fromhex(fields[2]))
            self.stop()

# Use the original SDK peripheral only when explicitly attached for this trial.
def native_enabled():
    return (Path.home()/'musepod/bluez-trial').is_file() and any(Path('/sys/class/bluetooth').glob('hci[0-9]*'))

def transport(name,on_write,on_disconnect):
    if not native_enabled():
        return BleServer(name,on_write,on_disconnect)
    from gi.repository import GLib
    class Native(SdkServer):
        def run(self):
            live.radio=self
            live.deadline=time.monotonic()+180
            def ready():
                live.phase='broadcast'
                live.note='BlueZ attivo. In Muse → Devices → Add Device seleziona '+name+'.'
                return False
            event=GLib.idle_add(ready)
            try:
                super().run()
            finally:
                if self._loop is None:
                    GLib.source_remove(event)
        def _handle_write(self,value,options):
            live.phase='phone'
            live.note='Telefono connesso a BlueZ. Conferma in Muse.'
            super()._handle_write(value,options)
        def _handle_device_change(self,interface,changed,invalidated,path=None):
            super()._handle_device_change(interface,changed,invalidated,path)
            if 'Connected' in changed and not changed['Connected']:
                live.phase='broadcast'
                live.note='Telefono scollegato. Cerca '+name+' in Muse.'
    return Native(name,on_write,on_disconnect)

from musegadget import ble_server
SdkServer=ble_server.BleServer
ble_server.BleServer=transport

class Muse:
    def __init__(self):
        self.note=''
        self.phase='starting'
        self.deadline=0
        self.name=''
        self.radio=None
        self.worker=None
        self.service=None
        self.avatars={'dark':Avatar(), 'light':Avatar()}
        self.presence=Presence()
        self.turn=None
        self.lock=threading.Lock()
        self.loop=asyncio.new_event_loop()
        threading.Thread(target=self.loop.run_forever,daemon=True).start()
        if self.paired(): self.connect()
    def paired(self): return bool(config.load_json(config.PAIRING_FILE))
    def connect(self):
        self.service=service.Service(identity.load_or_create(),NoCommands(),display_name='musePOD',guide=None)
        self.task=asyncio.run_coroutine_threadsafe(self.service.run(),self.loop)
    def status(self):
        if self.paired():
            link=self.service._routable() if self.service else None
            if link:
                turn=self.turn
                watching=self.presence.link is link and self.presence.connected
                return dict(state='online',note='Muse connesso',watching=watching,
                            approval=bool((turn and turn.link is link and turn.approval) or
                                          (watching and self.presence.approval)),
                            activity=self.presence.pose if watching else 'idle',
                            turn=turn.pose if turn and turn.link is link else None)
            return dict(state='connecting',note='Connessione a Muse in corso…')
        if self.worker and self.worker.is_alive():
            return dict(state='pairing',note=self.note,phase=self.phase,bluez=isinstance(self.radio,SdkServer),
                        seconds=max(0,int(self.deadline-time.monotonic())))
        bluez=native_enabled()
        return dict(state='offline',bluez=bluez,note=self.note or ('BlueZ pronto. Avvia l’abbinamento.' if bluez else 'Abbina questo PC dall’app Muse.'))
    def setup(self,token):
        os.environ[config.SDK_TOKEN_ENV]=token
        try:
            def opened(window):
                os.environ.pop(config.SDK_TOKEN_ENV,None)
                self.name=window.ble_name
            pair.pair(on_open=opened,timeout_s=180)
            if self.paired():
                if not self.service or self.task.done(): self.connect()
            elif 'rifiutato' not in self.note:
                if self.phase=='starting': self.note='Bluetooth non avviato. Verifica che sia attivo.'
                elif time.monotonic()>=self.deadline: self.note='Tempo scaduto. Avvia un nuovo abbinamento.'
                else: self.note='Abbinamento interrotto. Puoi riprovare.'
        except Exception as exc:
            self.note='Errore di abbinamento: '+type(exc).__name__
        finally:
            os.environ.pop(config.SDK_TOKEN_ENV,None)
            self.radio=None
    def start(self,token):
        with self.lock:
            if self.status()['state']!='offline': return self.status()
            if not isinstance(token,str) or not config._SDK_TOKEN.fullmatch(token.strip()):
                return dict(state='offline',note='Inserisci un token SDK Muse valido (mgst_…).')
            self.phase='starting'
            self.deadline=0
            self.note='Avvio Bluetooth…'
            self.worker=threading.Thread(target=self.setup,args=(token.strip(),),daemon=True)
            self.worker.start()
            return self.status()
    async def deliver(self,value):
        link=self.service._routable() if self.service else None
        if not link: return dict(error='Muse non è connesso.')
        sid=pod_session(self.service)
        async def send():
            if link is not self.service._routable(): raise ConnectionError
            if isinstance(value,bytes):
                return await link.send_voice(value,sid,device='mcu-wearable',output_modality='text')
            return await link.send_chat(value,sid,device='mcu-wearable')
        turn=TurnUpdates(link)
        self.turn=turn
        try:
            result=await self.service._send_and_wait(turn,send,sid,90)
        finally:
            if self.turn is turn: self.turn=None
        if turn.approval:
            return dict(reply=result.get('reply',''),approval=True)
        if result.get('reply'): return dict(reply=result['reply'])
        return dict(error='Nessuna risposta testuale. Controlla la conversazione nell’app Muse.' if result.get('ok') else 'Invio non confermato da Muse.')
    async def profile(self,options):
        link=self.service._routable() if self.service else None
        if 'watch' in options: self.presence.follow(link if options['watch'] is True else None)
        theme='light' if options.get('theme')=='light' else 'dark'
        return await self.avatars[theme].sync(self.service, options.get('force') is True,
            theme, options.get('animate') is not False)
    def request(self,action,data):
        if action=='status': return self.status()
        if action=='history':
            options=json.loads(data)
            job=asyncio.run_coroutine_threadsafe(read_history(self.service, options),self.loop)
            try: return job.result(18)
            except Exception:
                job.cancel()
                return dict(error='Impossibile caricare i messaggi. Riprova tra poco.')
        if action=='unwatch':
            self.loop.call_soon_threadsafe(self.presence.stop)
            return dict(ok=True)
        if action=='avatar':
            options=json.loads(data) if data.startswith(b'{') else {'force':data==b'refresh'}
            job=asyncio.run_coroutine_threadsafe(self.profile(options),self.loop)
            try: return job.result(22)
            except Exception:
                job.cancel()
                return dict(avatar='error')
        if action=='pair': return self.start(data.decode())
        if action=='cancel':
            if self.radio: self.radio.stop()
            return self.status()
        if action=='voice' and data.startswith(b'RIFF') and data[8:12]==b'WAVE': value=data
        elif action=='chat' and data.strip() and len(data)<=6000: value=data.decode()
        else: return dict(error='Messaggio non valido.')
        future=asyncio.run_coroutine_threadsafe(self.deliver(value),self.loop)
        try: return future.result(100)
        except Exception:
            future.cancel()
            return dict(error='Connessione interrotta. Verifica in Muse prima di reinviare.')

live=Muse()
