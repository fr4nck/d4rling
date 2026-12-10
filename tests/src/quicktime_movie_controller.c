/* SPDX-License-Identifier: GPL-3.0-or-later
 * Contract-derived i386 Movie Controller witness; no Apple oracle. */
#include <QuickTime/QuickTime.h>
#include <CarbonCore/MacErrors.h>
#include <CarbonCore/MacMemory.h>
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>
#include <string.h>
static unsigned checks, failures;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; printf("FAIL line=%d %s\n",__LINE__,#x); } } while(0)
static void put16(unsigned char *p, unsigned v) {p[0]=v;p[1]=v>>8;}
static void put32(unsigned char *p, unsigned v) {put16(p,v);put16(p+2,v>>16);}
static void wave_cases(void) {
    unsigned char b[300]={0};
    memcpy(b,"RIFF",4);put32(b+4,292);memcpy(b+8,"WAVEfmt ",8);
    put32(b+16,16);put16(b+20,1);put16(b+22,1);put32(b+24,600);
    put32(b+28,600);put16(b+32,1);put16(b+34,8);
    memcpy(b+36,"data",4);put32(b+40,256);
    for(unsigned i=0;i<256;i++)b[44+i]=(unsigned char)i;
    PointerDataRefRecord record={.data=b,.dataLength=sizeof(b)};
    PointerDataRefPtr ptr=&record;Movie m=NULL;
    OSErr err=NewMovieFromDataRef(&m,newMovieActive,NULL,(Handle)&ptr,PointerDataHandlerSubType);
    CHECK(err==noErr && m!=NULL);
    if(!m)return;
    CHECK(GetMovieDuration(m)==256 && GetMovieTimeScale(m)==600);
    Media media=GetTrackMedia(GetMovieIndTrack(m,1));CHECK(media!=NULL);
    Handle pcm=NewHandle(0);long bytes=0,count=0,index=0;TimeValue at=-1,duration=-1;short flags=0;
    CHECK(GetMediaSample(media,pcm,0,&bytes,0,&at,&duration,NULL,&index,256,&count,&flags)==noErr);
    CHECK(bytes==512 && count==256 && at==0 && duration==1);
    if(bytes==512)for(unsigned i=0;i<256;i++) {
        unsigned char *p=(unsigned char *)*pcm;
        uint16_t actual=p[2*i]|((uint16_t)p[2*i+1]<<8);
        CHECK(actual==(uint16_t)(((int)i-128)*256));
    }
    DisposeHandle(pcm);DisposeMovie(m);m=NULL;
    put16(b+32,2);
    CHECK(NewMovieFromDataRef(&m,0,NULL,(Handle)&ptr,PointerDataHandlerSubType)==badPublicMovieAtom && m==NULL);
    put16(b+32,1);put16(b+20,7);
    CHECK(NewMovieFromDataRef(&m,0,NULL,(Handle)&ptr,PointerDataHandlerSubType)==unimpErr && m==NULL);
    put16(b+20,1);record.dataLength=299;
    CHECK(NewMovieFromDataRef(&m,0,NULL,(Handle)&ptr,PointerDataHandlerSubType)==badPublicMovieAtom && m==NULL);
}
static void seek(MovieController mc, long t) {
    TimeRecord r={.value={.hi=0,.lo=(UInt32)t},.scale=600,.base=NULL};
    CHECK(MCDoAction(mc,mcActionGoToTime,&r)==noErr);
}
int main(void) {
    setvbuf(stdout,NULL,_IONBF,0);
    puts("QT_UP18_IDENTITY_PAUSE=2");sleep(2);
    CHECK(sizeof(void*)==4 && sizeof(long)==4 && sizeof(ComponentResult)==4);
    CHECK(sizeof(Rect)==8 && sizeof(TimeRecord)==16 && offsetof(ComponentParameters,params)==4);
    CHECK(mcNotVisible==8 && mcWithFrame==16 && kMCDoActionSelect==9);
    CHECK(EnterMovies()==noErr);
    wave_cases();
    Movie m=NewMovie(0);CHECK(m!=NULL);
    Track t=NewMovieTrack(m,0,0,0x100);CHECK(t!=NULL);
    Media media=NewTrackMedia(t,SoundMediaType,48000,NULL,0);CHECK(media!=NULL);
    Handle pcm=NewHandleClear(960000);
    SoundDescriptionHandle d=(SoundDescriptionHandle)NewHandleClear(sizeof(SoundDescription));
    CHECK(pcm!=NULL && d!=NULL);
    if(!pcm || !d) goto done;
    (*d)->descSize=sizeof(SoundDescription);(*d)->dataFormat=0x736f7774;
    (*d)->dataRefIndex=1;(*d)->numChannels=1;(*d)->sampleSize=16;
    (*d)->sampleRate=(UInt32)48000<<16;
    TimeValue at=-1;
    CHECK(BeginMediaEdits(media)==noErr);
    CHECK(AddMediaSample(media,pcm,0,960000,1,(SampleDescriptionHandle)d,480000,0,&at)==noErr);
    CHECK(EndMediaEdits(media)==noErr);
    CHECK(InsertMediaIntoTrack(t,0,0,480000,65536)==noErr);
    DisposeHandle(pcm);DisposeHandle((Handle)d);
    CHECK(GetMovieDuration(m)==6000);
    Rect box={7,7,7,7};GetMovieBox(m,&box);
    CHECK(GetMoviesError()==noErr && box.top==0 && box.right==0);
    CHECK(NewMovieController(m,NULL,mcNotVisible)==NULL && GetMoviesError()==paramErr);
    CHECK(NewMovieController(m,&box,0)==NULL && GetMoviesError()==unimpErr);
    CHECK(NewMovieController(m,&box,mcNotVisible|mcWithFrame)==NULL && GetMoviesError()==unimpErr);
    MovieController mc=NewMovieController(m,&box,mcNotVisible|mcTopLeftMovie);
    CHECK(mc!=NULL);
    if (!mc) goto done;
    CHECK(GetComponentInstanceStorage(mc)!=NULL);
    CHECK(CallComponentCanDo(mc,kMCDoActionSelect)==1);
    CHECK(CallComponentCanDo(mc,1234)==0);
    CHECK(MCDoAction(mc,1234,NULL)==unimpErr);
    CHECK(MCDoAction(mc,mcActionGetLooping,NULL)==paramErr);
    CHECK(MCDoAction(mc,mcActionGetPlayRate,NULL)==paramErr);
    CHECK(MCDoAction(mc,mcActionGoToTime,NULL)==paramErr);
    TimeRecord bad={{0,1},0,NULL};
    CHECK(MCDoAction(mc,mcActionGoToTime,&bad)==paramErr);
    Boolean loop=99;CHECK(MCDoAction(mc,mcActionGetLooping,&loop)==noErr && loop==0);
    seek(mc,1200);CHECK(GetMovieTime(m,NULL)==1200);
    CHECK(MCDoAction(mc,mcActionPlay,(void*)65536)==noErr);
    usleep(180000);CHECK(MCDoAction(mc,mcActionIdle,NULL)==noErr);
    TimeValue a=GetMovieTime(m,NULL);CHECK(a>1200 && a<1600);
    CHECK(MCDoAction(mc,mcActionPlay,NULL)==noErr);
    TimeValue held=GetMovieTime(m,NULL);usleep(160000);
    CHECK(GetMovieTime(m,NULL)==held);
    Fixed rate=-1;CHECK(MCDoAction(mc,mcActionGetPlayRate,&rate)==noErr && rate==0);
    CHECK(MCDoAction(mc,mcActionPlay,(void*)65536)==noErr);
    usleep(130000);CHECK(GetMovieTime(m,NULL)>held);
    CHECK(MCDoAction(mc,mcActionPlay,NULL)==noErr);
    seek(mc,3000);CHECK(GetMovieTime(m,NULL)==3000);
    seek(mc,5900);CHECK(MCDoAction(mc,mcActionPlay,(void*)65536)==noErr);
    usleep(350000);MoviesTask(m,0);
    CHECK(GetMovieTime(m,NULL)==6000 && GetMovieRate(m)==0 && IsMovieDone(m));
    SetMovieActiveSegment(m,600,300);CHECK(GetMoviesError()==noErr);
    seek(mc,840);
    CHECK(MCDoAction(mc,mcActionSetLooping,(void*)1)==noErr);
    CHECK(MCDoAction(mc,mcActionGetLooping,&loop)==noErr && loop==1);
    CHECK(MCDoAction(mc,mcActionPlay,(void*)65536)==noErr);
    usleep(730000);CHECK(MCDoAction(mc,mcActionIdle,NULL)==noErr);
    a=GetMovieTime(m,NULL);CHECK(a>=600 && a<900 && GetMovieRate(m)==65536 && !IsMovieDone(m));
    printf("LOOP_FORWARD position=%ld rate=%ld\n",(long)a,(long)GetMovieRate(m));
    CHECK(MCDoAction(mc,mcActionPlay,NULL)==noErr);
    seek(mc,630);CHECK(MCDoAction(mc,mcActionPlay,(void*)(intptr_t)-65536)==noErr);
    usleep(730000);CHECK(MCDoAction(mc,mcActionIdle,NULL)==noErr);
    a=GetMovieTime(m,NULL);CHECK(a>600 && a<=900 && GetMovieRate(m)==-65536);
    printf("LOOP_REVERSE position=%ld rate=%ld\n",(long)a,(long)GetMovieRate(m));
    CHECK(MCDoAction(mc,mcActionPlay,NULL)==noErr);
    CHECK(MCDoAction(mc,mcActionSetLoopIsPalindrome,(void*)1)==unimpErr);
    CHECK(MCDoAction(mc,mcActionSetLooping,NULL)==noErr);
    CHECK(MCDoAction(mc,mcActionGetLooping,&loop)==noErr && loop==0);
    SetMovieActiveSegment(m,700,0);seek(mc,700);
    CHECK(MCDoAction(mc,mcActionSetLooping,(void*)1)==noErr);
    CHECK(MCDoAction(mc,mcActionPlay,(void*)65536)==noErr);
    CHECK(GetMovieTime(m,NULL)==700 && GetMovieRate(m)==0);
    DisposeMovie(m);m=NULL;
    CHECK(MCDoAction(mc,mcActionPlay,NULL)==invalidMovie);
    Movie replacement=NewMovie(0);CHECK(replacement!=NULL);
    CHECK(MCDoAction(mc,mcActionIdle,NULL)==invalidMovie);
    DisposeMovie(replacement);
    DisposeMovieController(mc);CHECK(GetMoviesError()==noErr);
    CHECK(MCDoAction(mc,mcActionPlay,NULL)==badComponentInstance);
    DisposeMovieController(mc);CHECK(GetMoviesError()==paramErr);
    CHECK(MCDoAction(NULL,mcActionPlay,NULL)==badComponentInstance);
done:
    if(m)DisposeMovie(m);
    ExitMovies();
    printf("QT_UP18_CONTROLLER checks=%u failures=%u\n",checks,failures);
    return failures?1:0;
}
