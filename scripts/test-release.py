"""Only files under the temporary directory are used. No serial port access."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from release import BOARD, PREVIOUS, OFFSETS, inspect, publish, write


def bundle(folder, version):
    parts = []
    for offset in OFFSETS:
        buf = f'{offset}-{version}'.encode()
        name = sha256(buf).hexdigest()[:16]+'-test.bin'
        (folder/name).write_bytes(buf)
        parts.append(dict(path=name,offset=offset))
    write(folder/'manifest.json',dict(builds=[dict(chipFamily='ESP32-S3',parts=parts)],
                                      new_install_prompt_erase=True))
    return parts[-1]['path']


with TemporaryDirectory() as tmp:
    root = Path(tmp)
    out = root/'installer'
    for version in ('1','2','2'):
        name = bundle(root,version)
        publish(root,out,'12345678',version)
    active = out/'firmware'/BOARD
    rollback = out/'firmware'/PREVIOUS
    assert inspect(active)['musepod']=='2' and inspect(rollback)['musepod']=='1'
    (root/name).write_bytes(b'damaged')
    try:
        publish(root,out,'12345678','3')
    except ValueError:
        pass
    else:
        raise AssertionError('Modified firmware accepted')
    assert inspect(active)['musepod']=='2' and inspect(rollback)['musepod']=='1'
    print('Release rotation, repeated build and damaged package rejection OK')
