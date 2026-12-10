/* SPDX-License-Identifier: GPL-3.0-or-later
 * Movie PCM output through public AudioQueue Services. Linux audio stays in
 * CoreAudio; this layer owns only a bounded PCM snapshot and transport. */
#include <AudioToolbox/AudioQueue.h>
#include "qt_pcm_renderer.h"
struct qt_movie_audio {
    AudioQueueRef queue;
    pthread_mutex_t mutex;
    struct qt_pcm_transport transport;
    int16_t *samples;
    int64_t initial;
    int running, exhausted;
    OSStatus error;
    TimeValue begin;
    TimeScale scale;
};

static OSErr movie_audio_status(OSStatus status)
{
    if(!status)return noErr;
    if(status==memFullErr)return memFullErr;
    return unimpErr;
}

static void movie_audio_buffer(void *opaque, AudioQueueRef queue, AudioQueueBufferRef buffer)
{
    struct qt_movie_audio *a=opaque;
    pthread_mutex_lock(&a->mutex);
    if(!a->running){pthread_mutex_unlock(&a->mutex);return;}
    UInt32 frames=qt_pcm_render(&a->transport,buffer->mAudioData,buffer->mAudioDataBytesCapacity/4);
    buffer->mAudioDataByteSize=frames*4;
    if(!frames)a->exhausted=1;
    pthread_mutex_unlock(&a->mutex);
    OSStatus err=frames?AudioQueueEnqueueBuffer(queue,buffer,0,NULL):AudioQueueStop(queue,0);
    if(err){pthread_mutex_lock(&a->mutex);if(a->running)a->error=err;pthread_mutex_unlock(&a->mutex);}
}

static void movie_audio_dispose(struct MovieStorage *s)
{
    struct qt_movie_audio *a=s->audio;
    if(!a)return;
    pthread_mutex_lock(&a->mutex);a->running=0;pthread_mutex_unlock(&a->mutex);
    /* With NULL callback run loop, disposal waits for the callback thread.
     * The immutable snapshot survives until that quiescence. */
    AudioQueueDispose(a->queue,1);
    pthread_mutex_destroy(&a->mutex);free(a->samples);free(a);s->audio=NULL;
}

static int16_t movie_pcm_sample(const struct MovieTrackStorage *track, uint32_t frame, unsigned channel)
{
    const struct qt_mov_pcm_info *p=&track->pcm_info;
    unsigned c=p->channels==1?0:channel;
    const unsigned char *b=(const unsigned char *)track->pcm+((size_t)frame*p->channels+c)*2;
    uint16_t u=p->format=='twos'?((uint16_t)b[0]<<8)|b[1]:b[0]|((uint16_t)b[1]<<8);
    return (int16_t)u;
}

static OSErr movie_audio_start(struct MovieStorage *s)
{
    struct qt_timeline *tl=&s->value.timeline;
    Fixed rate=GetTimeBaseRate(s->timebase);
    s->audio_error=noErr;
    if(!rate || !s->active || tl->end<=tl->begin)return noErr;
    if(rate==INT32_MIN)return unimpErr;
    unsigned tracks=0;
    for(SInt32 i=0;i<s->track_count;i++) {
        struct MovieTrackStorage *t=s->tracks[i];
        if(!t->enabled || t->track.handler!=SoundMediaType)continue;
        if(!t->pcm || t->edits_error || t->pcm_info.bits_per_sample!=16 ||
           (t->pcm_info.channels!=1 && t->pcm_info.channels!=2) ||
           (t->pcm_info.format!='sowt' && t->pcm_info.format!='twos') ||
           t->media.scale<=0 || t->media.scale>65535)return unimpErr;
        ++tracks;
    }
    /* Movies without playable sound retain their already-qualified clock. */
    if(!tracks)return noErr;
    uint64_t frames=((uint64_t)(tl->end-tl->begin)*QT_PCM_RATE+tl->scale-1)/tl->scale;
    if(!frames || frames>16*1024*1024)return memFullErr;
    struct qt_movie_audio *a=calloc(1,sizeof(*a));
    if(!a)return memFullErr;
    a->samples=calloc((size_t)frames,4);
    if(!a->samples){free(a);return memFullErr;}
    a->begin=tl->begin;a->scale=tl->scale;
    /* Integer rational track-to-media mapping preserves every source sample
     * at 48 kHz, without quantizing audio to the Movie's coarse time scale. */
    for(uint32_t f=0;f<frames;f++) {
        uint64_t movie_num=(uint64_t)tl->begin*QT_PCM_RATE+(uint64_t)f*tl->scale;
        int64_t sum[2]={0,0};
        for(SInt32 i=0;i<s->track_count;i++) {
            struct MovieTrackStorage *t=s->tracks[i];
            if(!t->enabled || t->volume<=0 || t->track.handler!=SoundMediaType)continue;
            int64_t start=0;
            for(uint32_t e=0;e<t->edits.count;e++) {
                const struct qt_edit *edit=&t->edits.edits[e];
                int64_t end=start+edit->duration;
                if(movie_num>=(uint64_t)start*QT_PCM_RATE && movie_num<(uint64_t)end*QT_PCM_RATE) {
                    if(edit->rate!=65536){free(a->samples);free(a);return unimpErr;}
                    if(edit->media_time>=0) {
                        uint64_t media=(uint64_t)edit->media_time+
                            (movie_num-(uint64_t)start*QT_PCM_RATE)*(uint32_t)t->media.scale/((uint64_t)tl->scale*QT_PCM_RATE);
                        if(media<t->pcm_info.frame_count)
                            for(unsigned c=0;c<2;c++)sum[c]+=(int64_t)movie_pcm_sample(t,(uint32_t)media,c)*t->volume/256;
                    }
                    break;
                }
                start=end;
            }
        }
        /* Signed 8.8 Movie gain scales the mixed track gain.
         * Negative volume retains its magnitude but renders silence. */
        for(unsigned c=0;c<2;c++) {
            int64_t v=s->volume>0?sum[c]*s->volume/256:0;
            a->samples[2*f+c]=v>32767?32767:v<-32768?-32768:(int16_t)v;
        }
    }
    a->transport=(struct qt_pcm_transport){a->samples,(uint32_t)frames,
        (int64_t)((uint64_t)(tl->position-tl->begin)*QT_PCM_RATE*65536/(uint32_t)tl->scale),rate,
        mc_movie_looping(&s->handle_value),mc_movie_palindrome(&s->handle_value)};
    if(rate<0 && a->transport.phase>=(int64_t)frames*65536)a->transport.phase=(int64_t)(frames-1)*65536;
    a->initial=a->transport.phase;
    AudioStreamBasicDescription fmt={0};
    fmt.mSampleRate=QT_PCM_RATE;fmt.mFormatID=kAudioFormatLinearPCM;
    fmt.mFormatFlags=kAudioFormatFlagIsSignedInteger|kAudioFormatFlagIsPacked;
    fmt.mBytesPerPacket=4;fmt.mFramesPerPacket=1;fmt.mBytesPerFrame=4;fmt.mChannelsPerFrame=2;fmt.mBitsPerChannel=16;
    pthread_mutex_init(&a->mutex,NULL);
    OSStatus err=AudioQueueNewOutput(&fmt,movie_audio_buffer,a,NULL,NULL,0,&a->queue);
    if(err){pthread_mutex_destroy(&a->mutex);free(a->samples);free(a);return movie_audio_status(err);}
    s->audio=a;a->running=1;
    for(unsigned i=0;i<3 && !err;i++) {
        AudioQueueBufferRef buffer=NULL;err=AudioQueueAllocateBuffer(a->queue,8192,&buffer);
        if(!err)movie_audio_buffer(a,a->queue,buffer);
        if(!err)err=a->error;
    }
    if(!err)err=AudioQueueStart(a->queue,NULL);
    if(err){movie_audio_dispose(s);return movie_audio_status(err);}
    return noErr;
}

static int movie_audio_current(struct MovieStorage *s, TimeValue *value, Fixed *rate)
{
    struct qt_movie_audio *a=s->audio;if(!a)return 0;
    AudioTimeStamp stamp={0};
    OSStatus err=AudioQueueGetCurrentTime(a->queue,NULL,&stamp,NULL);
    pthread_mutex_lock(&a->mutex);OSStatus callback_error=a->error;int exhausted=a->exhausted;pthread_mutex_unlock(&a->mutex);
    int64_t end=(int64_t)a->transport.frames*65536;
    int64_t phase=a->initial;
    UInt32 running=1,size=sizeof(running);
    int drained=!a->transport.looping && exhausted && !callback_error &&
        !AudioQueueGetProperty(a->queue,kAudioQueueProperty_IsRunning,&running,&size) && !running;
    if(drained) {
        /* The first phase outside a reverse interval is negative.
         * Its folded public Movie position is still the start. */
        phase=a->transport.rate>0?end:-1;
    } else if(!err) {
        phase+=(int64_t)(stamp.mSampleTime*a->transport.rate);
    } else {
        s->audio_error=movie_audio_status(err);
        *value=s->value.timeline.position;
        *rate=0;
        return 1;
    }
    int direction;int64_t folded=qt_pcm_fold(phase,a->transport.frames,a->transport.looping,a->transport.palindrome,&direction);
    *value=a->begin+(TimeValue)((long double)folded*a->scale/(QT_PCM_RATE*65536.0L));
    if(*value>s->value.timeline.end)*value=s->value.timeline.end;
    if(*value<s->value.timeline.begin)*value=s->value.timeline.begin;
    *rate=a->transport.rate*direction;
    if(callback_error){s->audio_error=movie_audio_status(callback_error);*rate=0;}
    if(!a->transport.looping && (phase>=end || phase<0))*rate=0;
    return 1;
}

static OSErr movie_audio_restart(struct MovieStorage *s)
{
    movie_audio_dispose(s);
    OSErr err=movie_audio_start(s);s->audio_error=err;
    if(err)SetTimeBaseRate(s->timebase,0);
    return err;
}
