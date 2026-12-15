"""Device-scoped API. No account password or provider credentials in the client."""
import json
import os
from pathlib import Path
import secrets
import ssl
import threading
import urllib.error
import urllib.request
import certifi

STATE = Path.home()/'.local/state/musepod/cloud.json'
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
            store(dict(origin=ORIGIN, mac='02'+secrets.token_hex(5).upper()))
        return json.loads(STATE.read_text())


def call(route, data=None):
    if route not in ('device','claim','choose','chat','history','image'):
        raise ValueError('Invalid device operation')
    cfg=identity()
    base=cfg['origin']
    if not base.startswith('https://'): raise ValueError('HTTPS required')
    token=cfg.get('token')
    if not token and route!='claim':
        return dict(mac=cfg['mac'],paired=False,model='muse')
    headers={'Content-Type':'application/json','X-Pod':'1'}
    if token and route!='claim': headers['Authorization']='Bearer '+token
    body=json.dumps({**(data or {}),'mac':cfg['mac']}).encode()
    client=urllib.request.build_opener(NoRedirect(),urllib.request.HTTPSHandler(context=ssl.create_default_context(cafile=certifi.where())))
    req=urllib.request.Request(base+'/api/'+route,body,headers)
    try:
        with client.open(req,timeout=52 if route=='chat' else 25 if route=='image' else 8) as r:
            result=json.load(r)
    except urllib.error.HTTPError as e:
        try: error=json.load(e).get('error')
        except ValueError: error=None
        return dict(error=error or 'Servizio non disponibile.',mac=cfg['mac'],pair=e.code==401)
    except (OSError,ValueError):
        return dict(error='Console POD non raggiungibile.')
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
    if action=='chat': return call('chat',{'model':data.get('model'),'text':data.get('text')})
    if action=='history': return call('history')
    if action=='image': return call('image',{'id':data.get('id')})
    raise ValueError
