/* SPDX-License-Identifier: GPL-3.0-or-later
 * Private sample-domain transport. PCM is immutable, signed 16-bit stereo.
 * No allocation, framework calls, or Movie access on the rendering path. */
#ifndef QT_PCM_RENDERER_H
#define QT_PCM_RENDERER_H
#include <stdint.h>
#include <stddef.h>
#define QT_PCM_RATE 48000
struct qt_pcm_transport {
    const int16_t *samples;
    uint32_t frames;
    int64_t phase;
    int32_t rate;
    int looping, palindrome;
};
static int64_t qt_pcm_fold(int64_t phase, uint32_t frames, int loop, int palindrome, int *direction)
{
    int64_t end=(int64_t)(frames-(loop&&palindrome&&frames>1?1:0))*65536;
    *direction=1;
    if(!end)return 0;
    if(!loop) return phase<0?0:phase>end?end:phase;
    int64_t period=palindrome?2*end:end;
    phase%=period;if(phase<0)phase+=period;
    if(palindrome && phase>=end){phase=2*end-phase;*direction=-1;}
    return phase;
}
static uint32_t qt_pcm_render(struct qt_pcm_transport *t, int16_t *out, uint32_t want)
{
    uint32_t n=0;int64_t end=(int64_t)(t->frames-(t->looping&&t->palindrome&&t->frames>1?1:0))*65536;
    if(!end || !t->rate)return 0;
    while(n<want) {
        if(!t->looping && ((t->rate>0 && t->phase>=end)||(t->rate<0 && t->phase<0)))break;
        int direction;int64_t p=qt_pcm_fold(t->phase,t->frames,t->looping,t->palindrome,&direction);
        uint32_t i=(uint32_t)(p>>16),fraction=(uint32_t)p&65535;
        if(i>=t->frames){i=t->frames-1;fraction=0;}
        uint32_t j=i+1<t->frames?i+1:(t->looping&&!t->palindrome?0:i);
        for(unsigned c=0;c<2;c++) {
            int32_t a=t->samples[2*i+c],b=t->samples[2*j+c];
            out[2*n+c]=(int16_t)(a+((int64_t)(b-a)*fraction)/65536);
        }
        ++n;t->phase+=t->rate;
        if(t->looping) {
            int64_t period=t->palindrome?2*end:end;
            t->phase%=period;if(t->phase<0)t->phase+=period;
        }
    }
    return n;
}
#endif
