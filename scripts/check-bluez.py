"""Offline test. Never accesses a radio or registers a service."""
import os, tempfile, json
from pathlib import Path
from unittest.mock import patch
home=Path.home()
with tempfile.TemporaryDirectory() as tmp:
    os.environ['HOME']=tmp
    (Path(tmp)/'musepod').symlink_to(home/'musepod')
    import live
    from gi.repository import GLib
    from musegadget.ble_server import Advertisement, SERVICE_UUID
    assert not live.native_enabled()
    assert isinstance(live.transport('test',None,None),live.BleServer)
    name='MuseGadgetAABBCC'
    data=Advertisement.properties(type('Dummy',(),{'_local_name':name})())
    assert data['LocalName']==name
    assert data['ServiceUUIDs']==[SERVICE_UUID]
    assert list(data['ManufacturerData'][65535])==[0]
    def run(self):
        GLib.MainContext.default().iteration(False)
        assert live.live.phase=='broadcast'
        self._loop=object()
    live.live.name=name
    with patch('live.native_enabled',return_value=True),patch.object(live.SdkServer,'run',run):
        server=live.transport(name,lambda _:None,lambda:None)
        assert isinstance(server,live.SdkServer)
        server.run()
        assert name in live.live.note
        server._handle_write(b'test',{})
        assert live.live.phase=='phone'
    print('BlueZ: Windows fallback, SDK selection, name, UUID, flags and callbacks OK (no radio)')
