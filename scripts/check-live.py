import json
import tempfile, os
from pathlib import Path
test_home=tempfile.TemporaryDirectory()
real_home=Path.home()
os.environ['HOME']=test_home.name
(Path.home()/'musepod').symlink_to(real_home/'musepod')
from live import *
from musegadget import tls, network
from unittest.mock import AsyncMock
tls.client_context()
if os.environ.get('MUSEPOD_CHECK_NETWORK')=='1':
    print('API reachable', network.is_online())
model=service.Service(identity.load_or_create(),NoCommands(),display_name='musePOD',guide=None)
assert not model.describe().commands
assert not model.run_command('test',{})['ok']
async def test():
    link=AsyncMock()
    model._routable=lambda:link
    async def wait(session,send,sid,limit):
        await send()
        return dict(ok=True,reply='demo')
    model._send_and_wait=wait
    live.service=model
    assert (await live.deliver('Test'))['reply']=='demo'
    await live.deliver(b'voice')
    assert link.send_chat.await_count==link.send_voice.await_count==1
    assert link.send_voice.await_args.args[1]==link.send_chat.await_args.args[1]
asyncio.run(test())
print('Chat routing OK')

# Exercise the official setup path without publishing an identity or pairing.
from musegadget.ble_framing import ChunkAssembler
from tempfile import TemporaryDirectory
from unittest.mock import patch
class FakeTransport(BleServer):
    def run(self):
        self.payload=None
        self.write(b'{"action":"get_device_info"}')
        assert self.done.wait(7)
        assert self.payload['type']=='device_info'
    def send_packets(self,packets):
        assembler=ChunkAssembler()
        for packet in packets:
            value=assembler.feed(packet)
            if value: self.payload=json.loads(value)
        self.done.set()
    def stop(self): self.done.set()
with TemporaryDirectory() as state, patch.dict(os.environ,{config.STATE_DIR_ENV:state}), patch('live.BleServer',FakeTransport):
    result=pair.pair(on_open=lambda window:None,timeout_s=8)
    assert result.outcome==pair.PairOutcome.WINDOW_CLOSED
print('SDK setup transport OK')

# Both the browser dialog and the LVGL dial must identify the selected chat.
from io import BytesIO
import cloud_client
from reader import Reader

reader = Reader()
model_id = 'example/model~second'
with patch.object(cloud_client, 'call', return_value={'messages': []}) as remote:
    cloud_client.handle('history', json.dumps({'model': model_id}).encode())
    remote.assert_called_once_with('history', {'model': model_id})
    remote.reset_mock()
    pipe = BytesIO()
    state = (1, 'pod', 0, 0)
    reader.poll(pipe, state, live, 'ai-' + model_id)
    if reader.job:
        reader.job.result(3)
    reader.poll(pipe, state, live, 'ai-' + model_id)
    remote.assert_called_once_with('history', {'model': model_id})
    assert pipe.getvalue() == b'pod_history 1 0\n'
print('Cloud history model routing OK')

# Exercise the exact wire format of the audio bridge without using an account.
request_id = 'voice_test_request_01'
pcm = bytes(range(256))*125
device = dict(origin='https://example.invalid', mac='020102030405', token='fixture')
with patch.object(cloud_client, 'identity', return_value=device), \
     patch('urllib.request.build_opener') as opener:
    send = opener.return_value.open
    send.return_value = BytesIO(b'{"reply":"OK"}')
    assert cloud_client.call('voice', dict(model=model_id, requestId=request_id, pcm=pcm))['reply']=='OK'
    req = send.call_args.args[0]
    headers = {k.lower():v for k,v in req.header_items()}
    assert req.full_url=='https://example.invalid/api/voice' and req.data==pcm
    assert headers['x-pod-model']==model_id and headers['x-pod-request']==request_id
    assert headers['x-pod-mac']==device['mac'] and headers['authorization']=='Bearer fixture'
    assert headers['content-type']=='application/octet-stream'
    send.side_effect = TimeoutError()
    assert cloud_client.handle('recover',json.dumps({'requestId':request_id}).encode())['uncertain']
    req = send.call_args.args[0]
    assert req.full_url.endswith('/api/recover') and json.loads(req.data)==dict(requestId=request_id,mac=device['mac'])
print('Cloud audio and recovery routing OK')
