"""Exercise the actual voice-route selector and status events offline."""
import asyncio
from pathlib import Path
import subprocess
import sys
import tempfile
from unittest.mock import Mock, patch

with patch.dict(sys.modules, PIL=Mock(), av=None):
    from motion import TurnUpdates, approval_pending


async def notifications():
    class Link:
        async def subscribe_chat(self, *args, **kwargs):
            yield dict(event='agent.status',payload=dict(activity_code='needs_approval'))
            yield dict(event='message.assistant',payload=dict(display_text='yes'))
            yield dict(event='task.status',payload=dict(status=decision))
    for decision in ('user_confirmed','user_denied'):
        turn=TurnUpdates(Link())
        assert [turn.approval async for e in turn.subscribe_chat('pod',opened=None)] == [True,True,False]
    assert not approval_pending(dict(event='agent.status',payload=dict(activity_code='needs_approval',is_thread=True)),main=True)
    assert not approval_pending(dict(event='message.assistant',payload=dict(display_text='needs_approval')))


asyncio.run(notifications())
scripts=Path(__file__).parent.resolve()
src=(scripts/'pod_direct.c').read_text()
with tempfile.TemporaryDirectory() as d:
    unit=Path(d)/'voice.c'
    unit.write_text('''
#include <assert.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "pod_models.h"
#define heap_caps_calloc(n,size,caps) calloc(n,size)
#define strlcpy(dst,src,cap) snprintf(dst,cap,"%s",src)
static bool notes=true,in_call;
static bool muse_settings_voice_notes(void){return notes;}
static void muse_settings_set_voice_notes(bool v){notes=v;}
static bool muse_voice_in_call(void){return in_call;}
static bool pod_models_sync(void){return true;}
static bool set_value(const char *key,const char *id){return strcmp(id,"muse/live")!=0;}
''' + src[src.index('typedef struct {'):src.index('static const model_t models')] + '''
static const model_t models[]={{"muse","Muse","Default","",false,false},{"demo/test","Test","Demo","",false,false}};
''' + src[src.index('#define COUNT'):src.index('static _Atomic(const char *) notice')] +
    src[src.index('static int find_model'):src.index('static bool read_key')] +
    src[src.index('bool pod_live_enabled'):src.index('typedef struct {char *data;')] + '''
int main(void){
    loaded=true;
    pod_models_t *items=NULL;
    assert(!pod_live_enabled() && pod_models_request(NULL));
    assert(pod_models_poll(&items)==MODELS_READY && items->count==3 && !items->key);
    assert(!strcmp(items->items[1].id,"muse/live"));
    assert(pod_models_request(&items->items[1]) && pod_live_enabled());
    assert(!strcmp(pod_brand_id(),"muse/live"));
    in_call=true;
    assert(!pod_models_request(&items->items[0]));
    in_call=false;
    assert(!pod_models_request(&items->items[2]));
    configured=true;
    assert(pod_models_request(&items->items[2]) && !pod_live_enabled());
    unsigned owner; char dest[224];
    assert(pod_voice_route(dest,&owner)==1 && !strcmp(dest,"demo/test"));
    assert(pod_models_request(&items->items[0]) && !pod_live_enabled());
    assert(pod_voice_route(dest,&owner)==0 && !*dest);
    free(items);
}
''')
    subprocess.run(['cc','-I'+str(scripts),unit,'-o',Path(d)/'voice'],check=True)
    subprocess.run([Path(d)/'voice'],check=True)
print('Approval status, consent and denial events, Muse Live, notes and provider isolation OK')
