"""Offline tests using a synthetic portrait. No Muse session or device needed."""
import asyncio
import io
import os
import tempfile
from pathlib import Path
from unittest.mock import Mock, patch

from PIL import Image

home = Path.home()
with tempfile.TemporaryDirectory() as tmp:
    os.environ['HOME'] = tmp
    (Path(tmp)/'musepod').symlink_to(home/'musepod')
    import live
    from avatar import Avatar, still_path
    from motion import Presence, TurnUpdates, activity, fit_avatar

white = Image.new('RGB',(466,466),'white').tobytes()
for scale, edge in ((50,232),(70,326),(100,466)):
    display = Image.frombytes('RGB',(466,466),fit_avatar(white,scale))
    left, top, right, bottom = display.getbbox()
    assert left == top == (466-edge)//2 and right-left == bottom-top == edge
    assert display.getpixel((233,233)) == (255,255,255)

url = '/api/gadget/identity/avatar?variant=base&media=image&appearance=dark'
info = {'updated_ms': 123, 'avatar': {'image': {'dark': url},
        'still_renditions': {'sizes': [128, 512, 1024], 'formats': ['webp']}}}
assert still_path(info['avatar']) == url + '&size=512&format=webp'
for bad in ['https://example.com/', '/other', url + '\n', url + '#x']:
    try:
        still_path({'image': {'light': bad}})
    except ValueError:
        continue
    raise AssertionError('Unsafe path accepted')


async def test():
    raw = io.BytesIO()
    Image.new('RGB', (480, 480), 'red').save(raw, 'PNG')
    avatar = Avatar()
    service = Mock()
    link = service._routable()
    async def request(method, path, **kwargs):
        assert method == 'GET' and path == '/api/gadget/identity'
        assert kwargs['service'] == 'gadget'
        return dict(ok=True, status=200, response=dict(ok=True, result=info))
    link.request = request
    with patch('avatar.picture', return_value=(200, raw.getvalue())) as get:
        assert (await avatar.sync(service))['avatar'] == 'ready'
        assert len(avatar.ppm) == 466*466*3
        avatar.next_check = 0
        await avatar.sync(service)
        assert get.await_count == 1
        get.return_value = (502, None)
        failed = await avatar.sync(service, True)
        assert failed['avatar'] == 'error' and failed['available']
        service._routable.return_value = None
        assert (await avatar.sync(service))['avatar'] == 'offline'
        assert avatar.ppm is None

    events = [
        {'event':'message.user','payload':{'text':'example'}},
        {'event':'agent.status','payload':{'is_thread':True,'activity_code':'working'}},
        {'event':'agent.status','payload':{'is_thread':False,'activity_code':'making_something'}},
    ]
    assert [activity(row,main=True) for row in events] == [None,None,'making_something']
    done = asyncio.Event()
    async def subscribe(session_id=None, opened=None):
        for row in events:
            yield row
        if not session_id:
            done.set()
            await asyncio.Event().wait()
    link.subscribe_chat = subscribe
    turn = TurnUpdates(link)
    assert [row async for row in turn.subscribe_chat('pod',opened=None)] == events
    assert turn.pose == 'making_something'
    presence = Presence()
    presence.follow(link)
    await asyncio.wait_for(done.wait(),1)
    assert presence.connected and presence.pose == 'making_something'
    presence.stop()
    assert not presence.connected and presence.pose == 'idle'


asyncio.run(test())
print('Avatar selection, decoding, cache, disconnect and status events OK')
