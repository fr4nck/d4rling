/* SPDX-License-Identifier: GPL-3.0-or-later
 * Private RIFF/WAVE PCM reader from the public RIFF specification.
 * https://learn.microsoft.com/en-us/windows/win32/xaudio2/resource-interchange-file-format--riff-
 * https://www.mmsp.ece.mcgill.ca/Documents/AudioFormats/WAVE/WAVE.html
 * No allocation, I/O or output mutation on error. */
#ifndef QT_WAVE_PCM_H
#define QT_WAVE_PCM_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
struct qt_wave_pcm {
    const unsigned char *samples;
    size_t bytes;
    uint32_t rate, frames;
    uint16_t channels, bits;
};
enum { QT_WAVE_OK=0, QT_WAVE_NOT_WAVE=-1, QT_WAVE_BAD=-2, QT_WAVE_UNSUPPORTED=-3 };
static uint16_t qt_wave_u16(const unsigned char *p) { return p[0]|((uint16_t)p[1]<<8); }
static uint32_t qt_wave_u32(const unsigned char *p) { return (uint32_t)qt_wave_u16(p)|((uint32_t)qt_wave_u16(p+2)<<16); }
static int qt_wave_read(const void *data, size_t size, struct qt_wave_pcm *out)
{
    const unsigned char *b=data, *fmt=NULL, *pcm=NULL;
    size_t fmt_size=0, pcm_size=0;
    if (!b || !out || size<12 || memcmp(b,"RIFF",4) || memcmp(b+8,"WAVE",4))
        return QT_WAVE_NOT_WAVE;
    uint32_t riff_size=qt_wave_u32(b+4);
    if(riff_size<4 || (uint64_t)riff_size+8>size) return QT_WAVE_BAD;
    size_t end=(size_t)riff_size+8;
    for(size_t p=12;p<end;) {
        if(end-p<8) return QT_WAVE_BAD;
        uint32_t n=qt_wave_u32(b+p+4);
        if(n>end-p-8) return QT_WAVE_BAD;
        if(!memcmp(b+p,"fmt ",4)) {
            if(fmt) return QT_WAVE_UNSUPPORTED;
            fmt=b+p+8;fmt_size=n;
        } else if(!memcmp(b+p,"data",4)) {
            if(pcm) return QT_WAVE_UNSUPPORTED;
            pcm=b+p+8;pcm_size=n;
        }
        p+=8+(size_t)n;
        if(n&1) { if(p==end) return QT_WAVE_BAD; ++p; }
    }
    if(!fmt || fmt_size<16 || !pcm) return QT_WAVE_BAD;
    uint16_t tag=qt_wave_u16(fmt), channels=qt_wave_u16(fmt+2);
    uint32_t rate=qt_wave_u32(fmt+4), byte_rate=qt_wave_u32(fmt+8);
    uint16_t align=qt_wave_u16(fmt+12), bits=qt_wave_u16(fmt+14);
    if(tag!=1 || (channels!=1 && channels!=2) || (bits!=8 && bits!=16))
        return QT_WAVE_UNSUPPORTED;
    if(!rate || rate>65535) return QT_WAVE_UNSUPPORTED;
    if(align!=channels*(bits/8) || byte_rate!=rate*align || pcm_size%align)
        return QT_WAVE_BAD;
    if(!pcm_size || pcm_size/align>INT32_MAX) return QT_WAVE_UNSUPPORTED;
    struct qt_wave_pcm result={pcm,pcm_size,rate,(uint32_t)(pcm_size/align),channels,bits};
    *out=result;
    return QT_WAVE_OK;
}
#endif
