"""Exercise the prepared Lua VM, including its quotas, without a board."""
from pathlib import Path
import tempfile
import subprocess
from lua_build import CORE

root = Path.home()/'musepod/sdk/esp32/components/muse'
with tempfile.TemporaryDirectory() as tmp:
    src=Path(tmp)/'test.c'
    exe=Path(tmp)/'test'
    src.write_text(r'''
#include <stdio.h>
#include <assert.h>
#include "pod_lua_vm.h"
#include "test_defaults.h"
static pod_vm_t vm;
static pod_lua_view_t out;
static void check(const char *src,int code){
    assert(vm_start(&vm,src,strlen(src),&out)==code);
    vm_stop(&vm);
    assert(vm.used==0 && vm.peak<=HEAP_LIMIT);
}
int main(void){
    for(int i=0;i<3;i++){
        assert(vm_start(&vm,defaults[i],strlen(defaults[i]),&out)==200);
        printf("%s %s ",out.title,out.value);
        if(i==0){
            assert(!strcmp(out.value,"25:00"));
            assert(vm_frame(&vm,1,1000,&out)==200);
            assert(vm_frame(&vm,0,1501000,&out)==200 && !strcmp(out.value,"05:00"));
        }else if(i==1){
            assert(vm_frame(&vm,2,100,&out)==200 && !strcmp(out.value,"1"));
        }else{
            assert(vm_frame(&vm,1,500,&out)==200 && !strcmp(out.note,"Record 100/100"));
        }
        for(int t=0;t<5000;t++)assert(vm_frame(&vm,t%3,t*50,&out)==200);
        vm_stop(&vm);
        assert(vm.used==0);
        printf("peak %zu bytes\n",vm.peak);
    }
    check("while true do end",422);
    check("return function() while true do end end",422);
    check("local s='a' for i=1,25 do s=s..s end",422);
    check("return function() return io.open('file') end",422);
    check("return function() return os.time() end",422);
    check("return function() return 1 end",422);
    check("return function(",400);
    check("\x1bLua",400);
    puts("Lua apps, quotas, invalid code, isolation and cleanup OK");
}
''')
    import json
    names=['focus','contatore','ritmo']
    (Path(tmp)/'test_defaults.h').write_text('static const char *const defaults[]={' +
        ','.join(json.dumps((Path(__file__).parent/'lua'/(k+'.lua')).read_text()) for k in names)+'};')
    subprocess.run(['cc','-Os','-DLUAI_MAXCCALLS=20','-I',root,src,
                    *[root/'pod_lua'/(k+'.c') for k in CORE],'-lm','-o',exe],check=True)
    subprocess.run([exe],check=True,timeout=10)
