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
