"""Serve synthetic chat and short clips without loading the user profile."""
from pathlib import Path
import sys, os, io, runpy
from types import SimpleNamespace
root = Path.cwd()
sys.path.insert(0,str(root/'scripts'))
import tempfile, signal
state = tempfile.TemporaryDirectory()
(Path(state.name)/'musepod').symlink_to(Path.home()/'musepod')
os.environ['HOME']=state.name
os.environ['MUSEPOD_STORE_FIXTURE']=str(root/'.tools/shop/v1')
os.environ['MUSEPOD_SIM_STATE']=str(Path(state.name)/'simulator')
signal.signal(signal.SIGTERM,lambda *_:sys.exit(0))
from live import live
import avatar
from motion import av,KINDS
from PIL import Image,ImageDraw
from chat_history import pod_session
assert not live.paired()
def clip():
    buf=io.BytesIO()
    with av.open(buf,mode='w',format='mp4') as container:
        stream=container.add_stream('libx264', rate=12)
        stream.cctx.width=stream.cctx.height=160
        stream.cctx.pix_fmt='yuv420p'
        for n in range(24):
            img=Image.new('RGB',(160,160),(20,n*10,240-n*9))
            ImageDraw.Draw(img).ellipse((10+n,50,80+n,110),fill='white')
            for pkt in stream.encode(av.VideoFrame.from_image(img)):container.mux(pkt)
        for pkt in stream.encode():container.mux(pkt)
    return buf.getvalue()
movie=clip()
still=io.BytesIO()
Image.new('RGB',(200,200),'red').save(still,'PNG')
async def fake_picture(link,path):
    return 200,movie if 'movie' in path else still.getvalue()
avatar.picture=fake_picture
path='/api/gadget/identity/avatar?media='
image={t:path+'image' for t in ('light','dark')}
video={t:path+'movie' for t in ('light','dark')}
profile=dict(updated_ms=1,name='Profilo sintetico',avatar=dict(image=image,video_variants={k:video for k in KINDS},call_idle_videos=video,chat_theme_color='#3030fa'))
class Fake:
    def _http_headers(self):return {}
    async def request(self,method,path,**kwargs):
        if path.startswith('/chat/history?'):
            sid=pod_session(live.service) if 'session_id=' in path else None
            before=21 if 'before_seq=' in path else 41
            data=[dict(seq=i,visibility='public',role='assistant' if i%2 else 'user',payload=dict(session_id=sid,is_thread=False),display_text='Test sintetico '+str(i),occurred_at_ms=1710000000000) for i in range(before-20,before)]
            result=dict(has_more=before>21,chat_events=data)
        else:
            assert path=='/api/gadget/identity'
            result=profile
        return dict(ok=True,status=200,response=dict(ok=True,result=result))
link=Fake()
live.paired=lambda:True
live.service=SimpleNamespace(identity=SimpleNamespace(node_id='synthetic'), _routable=lambda:link)
import cloud_client
def virtual_device(action, body):
    if action=='info': return dict(mac='020000000009',model='muse',paired=False)
    return dict(error='Offline fixture')
cloud_client.handle=virtual_device
runpy.run_path(str(root/'scripts/server.py'),run_name='__main__')
