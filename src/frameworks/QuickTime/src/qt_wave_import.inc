/* SPDX-License-Identifier: GPL-3.0-or-later
 * Import the supported WAVE PCM subset through the ordinary Movie/Media APIs.
 * Unsigned 8-bit PCM is expanded exactly to signed 16-bit little-endian PCM.
 * This creates a sample-backed Movie; it does not render audio. */
#include "qt_wave_pcm.h"
static OSErr movie_from_wave(Movie *out, short flags, const void *data, size_t size)
{
    struct qt_wave_pcm wave;
    int status=qt_wave_read(data,size,&wave);
    if(status==QT_WAVE_NOT_WAVE) return noMovieFound;
    if(status==QT_WAVE_UNSUPPORTED) return unimpErr;
    if(status!=QT_WAVE_OK) return badPublicMovieAtom;
    if(wave.frames>(64*1024*1024)/(wave.channels*2)) return memFullErr;
    size_t bytes=(size_t)wave.frames*wave.channels*2;
    Handle pcm=NewHandle((Size)bytes);
    SoundDescriptionHandle desc=(SoundDescriptionHandle)NewHandleClear(sizeof(SoundDescription));
    if(!pcm || !desc) {
        if(pcm)DisposeHandle(pcm);
        if(desc)DisposeHandle((Handle)desc);
        return memFullErr;
    }
    unsigned char *dst=(unsigned char *)*pcm;
    if(wave.bits==16) memcpy(dst,wave.samples,bytes);
    else for(size_t i=0;i<wave.bytes;i++) {
        /* -32768..32512, with exact zero at unsigned sample 128. */
        uint16_t value=(uint16_t)(((int)wave.samples[i]-128)*256);
        dst[2*i]=(unsigned char)value;
        dst[2*i+1]=(unsigned char)(value>>8);
    }
    (*desc)->descSize=sizeof(SoundDescription);
    (*desc)->dataFormat='sowt';(*desc)->dataRefIndex=1;
    (*desc)->numChannels=wave.channels;(*desc)->sampleSize=16;
    (*desc)->sampleRate=wave.rate<<16;
    Movie movie=NewMovie(flags);
    OSErr err=movies_error;
    if(movie) {
        Track track=NewMovieTrack(movie,0,0,0x100);
        Media media=track?NewTrackMedia(track,SoundMediaType,(TimeScale)wave.rate,NULL,0):NULL;
        err=movies_error;
        if(media) {
            TimeValue at;
            err=BeginMediaEdits(media);
            if(!err)err=AddMediaSample(media,pcm,0,(Size)bytes,1,(SampleDescriptionHandle)desc,(long)wave.frames,0,&at);
            if(!err)err=EndMediaEdits(media);
            if(!err)err=InsertMediaIntoTrack(track,0,0,(TimeValue)wave.frames,65536);
        }
    }
    DisposeHandle(pcm);DisposeHandle((Handle)desc);
    if(err) { if(movie)DisposeMovie(movie);return err; }
    *out=movie;
    return noErr;
}
