"""Pass synthetic mixed messages through the simulator pipe without networking."""
import asyncio
import os
from pathlib import Path
import subprocess
from unittest.mock import patch, AsyncMock, Mock

with patch.dict('sys.modules',cloud_client=Mock()):
    import reader
    from reader import Reader, combined_history

service = Mock()
local = {'messages': [{'role':'assistant','text':'Primo','at':100}]}
cloud = {'messages': [{'role':'user','model':'example/demo','text':'Secondo','at':200},
                      {'role':'assistant','model':'example/demo','text':'È lungo '*800,'at':300}]}
with patch.object(reader,'read_history',AsyncMock(return_value=local)), patch.object(reader.cloud_client,'call',return_value=cloud) as call:
    rows = asyncio.run(combined_history(service))['messages']
    call.assert_called_once_with('history',{'all':True})
    assert [r['at'] for r in rows] == [100,200,300]
    call.side_effect = TimeoutError
    assert asyncio.run(combined_history(service)) == local

env = dict(os.environ, MUSE_SIM_BOARD='stopwatch', POD_STREAM='1', POD_HISTORY='1')
exe = Path(__file__).with_name('muse_simulator')
with subprocess.Popen([exe,'--headless'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,env=env) as proc:
    def frame(commands=b''):
        proc.stdin.write(commands+b'\n')
        proc.stdin.flush()
        meta = proc.stdout.readline().split()
        assert len(proc.stdout.read(466*466*4)) == 466*466*4
        return meta
    frame(b'sdk_token=1\npaired=1\nwifi=connected\nlink=online\nface=idle\n')
    for i in range(10): frame()
    frame(b'stroke=56,233;130,233;200,233;300,233;413,233;up\n')
    for i in range(15): state=frame()
    ticket=int(state[0])
    assert ticket and state[1]==b'pod',state
    Reader.send(proc.stdin,ticket,rows)
    assert frame()[2:]==[b'3',b'1']
    frame(b'tap=144,384\n')
    for i in range(5): state=frame()
    assert state[2:]==[b'3',b'2'],state
    proc.stdin.close()
    assert proc.wait(timeout=5)==0
print('Mixed history, offline fallback, long UTF-8 reply and simulator navigation OK')
