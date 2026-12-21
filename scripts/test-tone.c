/* Host test of the exact 16 kHz Live playback filter. No microphone or API. */
#include "pod_tone.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static void check_pitch(int profile, int semitones, double hz)
{
    pod_tone_t stream;
    tone_begin(&stream,profile);
    int crossings=0,previous=0;
    const int duration=16000*4;
    int16_t block[320];
    for (int base=0;base<duration;) {
        int n=(base%17==0)?79:320;
        if (base+n>duration) n=duration-base;
        for (int i=0;i<n;++i)
            block[i]=(int16_t)(16000*sin(2*M_PI*hz*(base+i)/16000));
        int16_t original[320];
        memcpy(original,block,n*2);
        assert(tone_process(&stream,block,n,320)==(size_t)n);
        if (!profile) assert(!memcmp(original,block,n*2));
        for (int i=0;i<n;++i) {
            if (previous<=0 && block[i]>0 && base+i>=16000) ++crossings;
            assert(abs(block[i])<=16000);
            previous=block[i];
        }
        base+=n;
    }
    double expected=hz*pow(2.,semitones/12.);
    assert(fabs(crossings/3.-expected)<expected*.012);
    if (hz==200) printf("profile %d, %.1f Hz (expected %.1f)\n",profile,crossings/3.,expected);
    int drained=0;
    for (int n;(n=tone_process(&stream,block,0,320));) {
        drained+=n;
        assert(drained<=TONE_TAIL);
    }
    assert(drained==(profile?TONE_TAIL:0));
    for (int i=0;i<320;i++) block[i]=i%2?INT16_MIN:INT16_MAX;
    for (int j=0;j<32;j++) tone_process(&stream,block,320,320);
    tone_begin(&stream,profile); /* an interruption must discard the whole tail */
    assert(!tone_process(&stream,block,0,320));
    memset(block,0,sizeof block);
    tone_process(&stream,block,320,320);
    for (int i=0;i<320;i++) assert(!block[i]);
}

int main(void)
{
    const int semitones[]={0,-2,-4,2,4};
    for (int i=0;i<POD_TONES;i++) {
        check_pitch(i,semitones[i],97);
        check_pitch(i,semitones[i],200);
        check_pitch(i,semitones[i],317);
    }
    puts("Natural bypass, pitch, timing, clipping, tail and interruption OK");
}
