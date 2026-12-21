"""Device-scoped API. No account password or provider credentials in the client."""
import json
import subprocess
import base64
import re
import os
from pathlib import Path
import secrets
import ssl
import threading
import urllib.error
import urllib.request
import certifi

LOCAL = os.environ.get('MUSEPOD_LOCAL')=='1'
STATE = Path.home()/'.local/state/musepod'/('localhost/device.json' if LOCAL else 'cloud.json')
ORIGIN = 'https://pod.pubblica.app'
lock = threading.Lock()


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *args):
        return None


def store(data):
    STATE.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    tmp = STATE.with_suffix('.'+secrets.token_hex(6))
    with os.fdopen(os.open(tmp, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600),'w') as f:
        json.dump(data,f)
    tmp.replace(STATE)


def identity():
    with lock:
        if not STATE.exists():
            if LOCAL: raise RuntimeError('Configura prima la console locale.')
            store(dict(origin=ORIGIN, mac='02'+secrets.token_hex(5).upper()))
        return json.loads(STATE.read_text())


def call(route, data=None):
    if route not in ('device','claim','choose','chat','voice','recover','history','image'):
        raise ValueError('Invalid device operation')
    cfg=identity()
    base=cfg['origin']
    if not LOCAL and not base.startswith('https://'): raise ValueError('HTTPS required')
    token=cfg.get('token')
    if not LOCAL and not token and route!='claim':
        return dict(mac=cfg['mac'],paired=False,model='muse')
    headers={'Content-Type':'application/json','X-Pod':'1'}
    if not LOCAL and token and route!='claim': headers['Authorization']='Bearer '+token
    if route=='voice':
        if not re.fullmatch(r'[A-Za-z0-9._:/~+-]{1,224}',data['model']) or not re.fullmatch(r'[a-zA-Z0-9_-]{16,80}',data['requestId']):
            raise ValueError('Invalid audio destination')
        headers.update({'Content-Type':'application/octet-stream','X-Pod-Model':data['model'],
                        'X-Pod-Request':data['requestId'],'X-Pod-Mac':cfg['mac']})
        body=data['pcm']
    else:
        body=json.dumps({**(data or {}),'mac':cfg['mac']}).encode()
    if LOCAL:
        if route=='claim': return dict(error='Simulatore locale già configurato.')
        packet=json.dumps(dict(route=route,headers=headers,body=base64.b64encode(body).decode())).encode()
        try:
            data=subprocess.run(['node.exe','cloud/simulator.mjs'],cwd=Path(__file__).resolve().parents[1],
                                input=packet,capture_output=True,timeout=60,check=True)
            return json.loads(data.stdout)
        except (OSError,ValueError,subprocess.SubprocessError):
            return dict(error='Console locale non raggiungibile.',uncertain=True)
    client=urllib.request.build_opener(NoRedirect(),urllib.request.HTTPSHandler(context=ssl.create_default_context(cafile=certifi.where())))
    req=urllib.request.Request(base+'/api/'+route,body,headers)
    try:
        with client.open(req,timeout=52 if route in ('chat','voice') else 25 if route=='image' else 8) as r:
            result=json.load(r)
    except urllib.error.HTTPError as e:
        try: error=json.load(e).get('error')
        except ValueError: error=None
        return dict(error=error or 'Servizio non disponibile.',mac=cfg['mac'],pair=e.code==401,
                    uncertain=e.code>=500)
    except (OSError,ValueError):
        return dict(error='Console POD non raggiungibile.',uncertain=True)
    if route=='claim':
        if result.get('mac')!=cfg['mac'] or not result.get('token'):
            return dict(error='Abbinamento non riuscito.')
        with lock: store({**cfg,'token':result['token']})
        return dict(ok=True)
    return result


def handle(action,body):
    data=json.loads(body or b'{}')
    if not isinstance(data,dict): raise ValueError
    if action=='info':
        result=call('device')
        result.pop('otp',None)
        return result
    if action=='otp':
        r=call('device')
        return dict(otp=r.get('otp'),error=r.get('error'))
    if action=='claim': return call('claim',{'code':data.get('code')})
    if action=='choose': return call('choose',{'model':data.get('model')})
    if action in ('chat','history','recover'):
        fields={'chat':('model','text','requestId'),'history':('model','before','all'),'recover':('requestId',)}
        return call(action,{k:data[k] for k in fields[action] if k in data})
    if action=='image': return call('image',{'id':data.get('id')})
    raise ValueError
