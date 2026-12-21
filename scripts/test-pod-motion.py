"""Exercise the prepared TriviaPOD worker with the SDK's virtual clock and decoder."""
from pathlib import Path
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path.home() / 'musepod/sdk/esp32/tests'))
import test_avatar_motion_runtime as sdk


with tempfile.TemporaryDirectory() as tmp:
    stage = Path(tmp)
    sdk.stage_motion(stage)
    unit = bytes.fromhex('00000001091000000165616263')
    pack = sdk.clips.make_pack(bytes(32), {'idle': [unit] * 8}, edge=192)
    (stage / 'pack.dat').write_bytes(bytes(32) + pack)
    # Keep the SDK fakes, replacing the memory report and UI clock tick.
    harness = sdk.HARNESS.split('void vTaskDelay(')[0]
    start = harness.index('size_t heap_caps_get_free_size')
    end = harness.index('void vTaskDeleteWithCaps', start)
    harness = harness[:start] + r'''
atomic_bool pod_avatar_scrolling;
bool muse_vdec_no_memory(const muse_vdec_t *d) {(void)d;return false;}
static size_t available;
size_t heap_caps_get_free_size(unsigned caps) {
    return caps & MALLOC_CAP_SPIRAM ? available : 32*1024;
}
''' + harness[end:] + r'''
void vTaskDelay(TickType_t ticks) {
    clock_us+=ticks*1000;
    atomic_store(&s_last_ui,clock_us);
    if(atomic_load(&s_frames)>=24)selected=MUSE_AVATAR_BUILTIN;
}
static void play(void) {
    muse_pose_t pose={.mode=MUSE_MODE_IDLE};
    muse_avatar_motion_tick(&pose);
    assert(queued);
    void (*fn)(void *)=queued;queued=NULL;fn(NULL);
    assert(!atomic_load(&s_running) && !atomic_load(&s_failed));
    assert(!allocations && opens==closes);
}
int main(void) {
    uint8_t key[32]={0};
    muse_avatar_motion_bind(key,key);
    /* No room for pack, then pack only. Neither should disable motion. */
    for(available=1024*1024;available<=1408*1024;available+=384*1024) {
        play();
        assert(decoded==0 && atomic_load(&s_retry_after)>clock_us);
        clock_us=atomic_load(&s_retry_after);
    }
    available=1664*1024;
    play();
    assert(opens==3 && decoded==24 && !atomic_load(&s_errors));
    puts("POD animation recovered from memory pressure and played three loops");
}
'''
    (stage / 'test.c').write_text(harness)
    subprocess.run(['cc', '-std=gnu11', '-DCONFIG_MUSE_BOARD_M5STACK_TRIVIAPOD=1',
                    '-ffunction-sections', '-fdata-sections', *sdk.LINK_GC,
                    *sdk.sanitizer_flags(), '-I', tmp, 'test.c', sdk.MUSE / 'muse_avatar_pack.c',
                    '-o', 'motion'], cwd=tmp, check=True)
    subprocess.run([stage / 'motion'], cwd=tmp, check=True, timeout=10)
