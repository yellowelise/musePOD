"""Stage just the Lua core and auxiliary API. Keep downloads outside the SDK."""
import hashlib
import io
from pathlib import Path
import tarfile
import urllib.request

SHA = '2335b6c582a52654f94612bf10d2f4672805d05329aa6568b1d8cd9e5c6fb8e6'
CORE = ('lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes '
        'lparser lstate lstring ltable ltm lundump lvm lzio lauxlib').split()

def install(root, source, write, direct):
    config = root/'pod_lua.cmake'
    if not direct:
        write(config, '# Lua disabled for hosted builds\n')
        return
    filename = 'lua-5.4.9.tar.gz'
    cache = source.parent/'.tools'/filename
    if cache.exists():
        data = cache.read_bytes()
    else:
        with urllib.request.urlopen('https://www.lua.org/ftp/'+filename, timeout=40) as site:
            data = site.read(500000)
    if hashlib.sha256(data).hexdigest()!=SHA:
        raise RuntimeError('Invalid Lua download')
    if not cache.exists():
        cache.parent.mkdir(exist_ok=True)
        cache.write_bytes(data)
    folder = root/'pod_lua'
    folder.mkdir(exist_ok=True)
    with tarfile.open(fileobj=io.BytesIO(data), mode='r:gz') as archive:
        for entry in archive:
            name = Path(entry.name).name
            if entry.isfile() and entry.name=='lua-5.4.9/src/'+name and (
                    name.endswith('.h') or name in [f'{f}.c' for f in CORE]):
                text=archive.extractfile(entry).read().decode('utf-8')
                if name=='luaconf.h':
                    text=text.replace('#define LUA_32BITS\t0','#define LUA_32BITS\t1')
                write(folder/name,text)
    for name in ('pod_lua.c','pod_lua.h','pod_lua_vm.h','pod_canvas.h','pod_engine.h','pod_store.h','pod_store_io.h','pod_store_view.h'):
        write(root/name,(source/name).read_text())
    files=' '.join('pod_lua/'+f+'.c' for f in CORE)
    write(config,'''if(CONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD AND CONFIG_HOMEHUB_DAEMON_REQUESTS AND CONFIG_MUSE_HATCH)
    list(APPEND srcs pod_lua.c '''+files+''')
    set_source_files_properties('''+files+''' PROPERTIES COMPILE_OPTIONS "-Os;-Wno-error;-DLUAI_MAXCCALLS=20")
endif()
''')
