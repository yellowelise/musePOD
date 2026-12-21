/* Included by the generated voice task. Both preview and Live playback
 * own the codec here, never in the display task. */
#include "pod_tone.h"
#include "esp_attr.h"
_Static_assert(MUSE_AUDIO_RATE==16000, "Recalculate the splice window for this rate");
static EXT_RAM_BSS_ATTR pod_tone_t tone_stream;
static atomic_int tone_request; /* 0 idle, 1..5 pending/playing, -1 failed */

bool pod_tone_preview(int profile)
{
    if (profile<0 || profile>=POD_TONES || muse_voice_in_call() ||
        muse_state_mode(NULL)!=MUSE_MODE_IDLE || muse_state_asleep()) return false;
    tone_request=profile+1;
    muse_state_nudge();
    return true;
}

void pod_tone_cancel(void) { tone_request=0; }
int pod_tone_preview_status(void) { return tone_request; }

static void tone_play_sample(void)
{
    int request=tone_request;
    if (request<=0) return;
    int16_t *pcm=NULL;
    static int16_t block[MUSE_AUDIO_CHUNK];
    muse_wakeword_set_playback(true);
    size_t count=muse_hatch_mp3_selftest(&pcm);
    bool ok=count && pcm;
    tone_begin(&tone_stream,request-1);
    for (size_t pos=0; ok && tone_request==request && !muse_state_asleep() &&
         muse_state_mode(NULL)==MUSE_MODE_IDLE && muse_settings_speaker_on() &&
         !uxQueueMessagesWaiting(s_queue); ) {
        size_t n=count-pos;
        if (n>MUSE_AUDIO_CHUNK) n=MUSE_AUDIO_CHUNK;
        if (n) memcpy(block,pcm+pos,n*sizeof *block);
        pos+=n;
        size_t frames=tone_process(&tone_stream,block,n,MUSE_AUDIO_CHUNK);
        if (!frames) break;
        ok=muse_audio_write(block,frames)==ESP_OK;
    }
    free(pcm);
    muse_wakeword_set_playback(false);
    pre_reset();
    atomic_compare_exchange_strong(&tone_request,&request,ok ? 0 : -1);
}
