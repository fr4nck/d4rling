
/* SPDX-License-Identifier: GPL-3.0-or-later */
#include <QuickTime/QuickTime.h>
#include <CarbonCore/Files.h>
#include <CarbonCore/MacErrors.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

static unsigned checks,failures;
#define C(x) do { ++checks; if(!(x)) { ++failures; \
    printf("FAIL line=%d %s\n",__LINE__,#x); } } while(0)

static uint64_t now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;
}
static void pump(Movie m,unsigned ms) {
    uint64_t end=now()+(uint64_t)ms*1000000;
    while(now()<end){MoviesTask(m,0);usleep(10000);}
}
int main(int argc,char **argv) {
    setvbuf(stdout,NULL,_IONBF,0);
    if(argc!=3)return 90;
    char path[256];
    int n=snprintf(path,sizeof(path),"/Volumes/SystemRoot%s",argv[1]);
    if(n<0||n>255)return 91;
    unsigned char counted[256];
    counted[0]=(unsigned char)n;
    memcpy(counted+1,path,n);
    FSSpec spec;
    short ref=-1,id=0;
    Movie m=NULL;
    MovieController mc=NULL;
    Rect box={0};

    C(EnterMovies()==0);
    C(FSMakeFSSpec(0,0,counted,&spec)==0);
    C(OpenMovieFile(&spec,&ref,fsRdPerm)==0);
    C(NewMovieFromFile(&m,ref,&id,NULL,newMovieActive,NULL)==0);
    C(m!=NULL);
    if(!m)goto done;
    CloseMovieFile(ref);ref=-1;
    mc=NewMovieController(m,&box,mcNotVisible);
    C(mc!=NULL);
    if(!mc)goto done;

    TimeValue duration=GetMovieDuration(m);
    TimeScale scale=GetMovieTimeScale(m);
    Track t=GetMovieIndTrack(m,1);

    C(t!=NULL);
    C(duration==2*scale);
    if(!t||scale<=0||duration<=0)goto done;

    /* Allow the host to authenticate the actual mapped providers. */
    puts("QT_UP19_R1_IDENTITY_READY=1");
    sleep(2);

    const char *mode=argv[2];

    if(!strcmp(mode,"gain")||!strcmp(mode,"livegain")) {
        C(GetMovieVolume(m)==256);
        C(GetTrackVolume(t)==256);

        SetTrackVolume(t,128);
        C(GetMoviesError()==0);
        C(GetTrackVolume(t)==128);

        if(!strcmp(mode,"gain")){
            SetMovieVolume(m,128);
            C(GetMoviesError()==0);
            C(GetMovieVolume(m)==128);
        }
    }

    Fixed rate=65536;

    if(!strcmp(mode,"reverse")){
        SetMovieTimeValue(m,duration);
        C(GetMoviesError()==0);
        rate=-65536;
    }
    if(!strcmp(mode,"half"))rate=32768;

    SetMovieRate(m,rate);
    OSErr error=GetMoviesError();
    C(error==0);
    if(error)goto done;

    if(!strcmp(mode,"dispose")){
        pump(m,350);
        C(GetMovieTime(m,NULL)>0);
        C(GetMovieRate(m)==rate);
        DisposeMovie(m);m=NULL;
        DisposeMovieController(mc);mc=NULL;
        puts("DISPOSE_WHILE_PLAYING=COMPLETE");
        goto done;
    }

    if(!strcmp(mode,"livegain")){
        pump(m,350);

        SetMovieVolume(m,128);
        C(GetMoviesError()==0);
        C(GetMovieVolume(m)==128);
        pump(m,350);

        SetMovieVolume(m,-128);
        C(GetMoviesError()==0);
        C(GetMovieVolume(m)==-128);
        TimeValue muted=GetMovieTime(m,NULL);
        pump(m,350);
        C(GetMovieTime(m,NULL)>muted);

        SetMovieVolume(m,256);
        C(GetMoviesError()==0);
        C(GetMovieVolume(m)==256);
        pump(m,350);
        StopMovie(m);
        C(GetMoviesError()==0);
        goto done;
    }

    pump(m,rate==32768?4700:2700);

    TimeValue pos=GetMovieTime(m,NULL);
    Fixed finalrate=GetMovieRate(m);
    Boolean ended=IsMovieDone(m);

    printf("END_POSITION=%ld RATE=%ld DONE=%d\n",
           (long)pos,(long)finalrate,(int)ended);

    C(pos==(rate<0?0:duration));
    C(finalrate==0);
    C(ended!=0);
    pump(m,200);
    C(GetMovieTime(m,NULL)==pos);

done:
    if(m){
        StopMovie(m);
        if(mc)DisposeMovieController(mc);
        DisposeMovie(m);
    }else if(mc){
        DisposeMovieController(mc);
    }
    if(ref>=0)CloseMovieFile(ref);
    ExitMovies();

    printf("QT_UP19_R1 checks=%u failures=%u\n",checks,failures);
    return failures?1:0;
}
