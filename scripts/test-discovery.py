"""Check advertising only. No token, pairing or messages."""
import os, tempfile, time, threading
from pathlib import Path
with tempfile.TemporaryDirectory() as tmp:
    home=Path.home()
    os.environ['HOME']=tmp
    (Path(tmp)/'musepod').symlink_to(home/'musepod')
    from live import live,BleServer
    radio=BleServer('test',lambda _:None,lambda:None)
    live.worker=threading.Thread(target=radio.run,daemon=True)
    live.worker.start()
    try:
        for i in range(60):
            if live.phase!='starting': break
            time.sleep(.1)
        result=live.status()
        print(result['state'],result.get('phase'),result.get('seconds'))
        assert result.get('phase')=='broadcast'
    finally:
        radio.stop()
        live.worker.join(4)
        assert not live.worker.is_alive()
