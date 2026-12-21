/* Streaming pitch shifter for 16 kHz mono playback. Two read heads share
 * a short delay line. At each splice, choose a nearby matching waveform
 * before crossfading. The microphone never goes through this code. */
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "pod_tone_api.h"

enum { TONE_RING=512, TONE_Q=4096, TONE_FADE=96, TONE_TAIL=400 };
typedef struct {
    int16_t samples[TONE_RING];
    unsigned head;
    int profile, delay, delta, jump, fade, previous, tail;
} pod_tone_t;

static void tone_begin(pod_tone_t *s, int profile)
{
    /* Q12 increments for 0, -2, -4, +2 and +4 semitones. */
    static const int step[POD_TONES]={0,447,845,-502,-1065};
    memset(s,0,sizeof *s);
    if (profile<=POD_NATURAL || profile>=POD_TONES) return;
    s->profile=profile;
    s->delta=step[profile];
    s->delay=(s->delta>0 ? 80 : 288)*TONE_Q;
}

static int tone_read(const pod_tone_t *s, int delay)
{
    unsigned at=s->head-(unsigned)(delay/TONE_Q);
    int a=s->samples[at & (TONE_RING-1)], b=s->samples[(at-1) & (TONE_RING-1)];
    return a+(b-a)*(delay%TONE_Q)/TONE_Q;
}

static int tone_splice(const pod_tone_t *s)
{
    /* Compare a 9 ms region, using both the past and the part of the
     * upcoming overlap already in the ring. At 16 kHz a period of 64..240
     * samples also covers multiples of higher fundamentals. */
    int sign=s->delta>0 ? -1 : 1;
    unsigned at=s->head-(unsigned)(s->delay/TONE_Q);
    unsigned best=UINT32_MAX;
    int jump=0;
    for (int lag=64; lag<=240; lag++) {
        unsigned error=0;
        for (int j=-96; j<48; j+=3) {
            int diff=s->samples[(at+j)&(TONE_RING-1)]-
                     s->samples[(at+j-sign*lag)&(TONE_RING-1)];
            diff/=8;
            error+=(unsigned)(diff*diff);
            if (error>=best) break;
        }
        if (error<best) { best=error; jump=sign*lag*TONE_Q; }
    }
    return jump;
}

/* Preserve the input block length. A zero-length read plays out the last
 * buffered syllable into a writable buffer of capacity frames. */
static size_t tone_process(pod_tone_t *s, int16_t *pcm, size_t n, size_t capacity)
{
    if (!s->profile) return n;
    if (n) s->tail=TONE_TAIL;
    else {
        if (!s->tail) return 0;
        n=(size_t)s->tail<capacity ? (size_t)s->tail : capacity;
        memset(pcm,0,n*sizeof *pcm);
        s->tail-=(int)n;
    }
    for (size_t i=0;i<n;i++) {
        int x=pcm[i];
        /* Gently soften the lower voices and limit highs before upsampling
         * pitch. Keep the gain bounded, even on hard consonants. */
        int mix=s->profile==POD_WARM ? 2 : 1;
        s->samples[s->head & (TONE_RING-1)]=(x*(4-mix)+s->previous*mix)/4;
        s->previous=x;
        if (!s->fade && (s->delay>=352*TONE_Q || s->delay<=56*TONE_Q)) {
            s->jump=tone_splice(s);
            s->fade=TONE_FADE;
        }
        int v=tone_read(s,s->delay);
        if (s->fade) {
            int b=tone_read(s,s->delay+s->jump);
            v=(s->fade*v+(TONE_FADE-s->fade)*b)/TONE_FADE;
            if (!--s->fade) s->delay+=s->jump;
        }
        pcm[i]=(int16_t)v;
        s->head++;
        s->delay+=s->delta;
    }
    return n;
}
