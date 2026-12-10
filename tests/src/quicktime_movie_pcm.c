/* SPDX-License-Identifier: GPL-3.0-or-later
 * New PCM integration witness. No replay of the QT-UP18 948 assertions. */
#include <QuickTime/QuickTime.h>
#include <CarbonCore/Files.h>
#include <CarbonCore/MacErrors.h>
#include <AudioToolbox/AudioQueue.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
static unsigned checks,failures;
#define C(x) do{++checks;if(!(x)){++failures;printf("FAIL %d %s\n",__LINE__,#x);}}while(0)
static uint64_t now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (uint64_t)t.tv_sec*1000000000+t.tv_nsec;}
static void pump(Movie m,int ms){uint64_t start=now(),until=start+(uint64_t)ms*1000000;unsigned calls=0;while(now()<until){MoviesTask(m,0);usleep(10000);++calls;}printf("WAIT requested_ms=%d observed_ms=%llu calls=%u\n",ms,(unsigned long long)((now()-start)/1000000),calls);}
int main(int argc,char**argv){
 setvbuf(stdout,NULL,_IONBF,0);puts("QT_UP19_IDENTITY_PAUSE=2");sleep(2);
 if(argc<3)return 90;
 char path[256];snprintf(path,sizeof(path),"%s%s",strncmp(argv[1],"/Volumes/SystemRoot/",20)?"/Volumes/SystemRoot":"",argv[1]);
 unsigned char counted[256];size_t n=strlen(path);if(n>255)return 91;counted[0]=n;memcpy(counted+1,path,n);
 FSSpec spec;short ref=-1,id=0;Movie m=NULL;MovieController mc=NULL;Rect box={0};
 C(EnterMovies()==0);C(FSMakeFSSpec(0,0,counted,&spec)==0);C(OpenMovieFile(&spec,&ref,fsRdPerm)==0);
 OSErr err=NewMovieFromFile(&m,ref,&id,NULL,newMovieActive,NULL);printf("IMPORT error=%d movie=%p\n",err,m);C(!err&&m);if(!m)goto done;
 CloseMovieFile(ref);ref=-1;mc=NewMovieController(m,&box,mcNotVisible);C(mc!=NULL);
 if(!strcmp(argv[2],"clock")){
  SetMovieActive(m,0);C(GetMoviesError()==0);
  SetMovieActiveSegment(m,300,300);C(GetMoviesError()==0);
  C(MCDoAction(mc,mcActionSetLooping,(void*)1)==0);
  C(MCDoAction(mc,mcActionSetLoopIsPalindrome,(void*)1)==0);
  Boolean enabled=0;C(MCDoAction(mc,mcActionGetLoopIsPalindrome,&enabled)==0&&enabled);
  StartMovie(m);C(GetMoviesError()==0);pump(m,700);
  TimeValue pos=GetMovieTime(m,NULL);Fixed rate=GetMovieRate(m);
  printf("CLOCK_PALINDROME position=%ld rate=%ld\n",(long)pos,(long)rate);
  C(pos>300&&pos<600);C(rate<0);StopMovie(m);TimeValue hold=GetMovieTime(m,NULL);pump(m,150);C(GetMovieTime(m,NULL)==hold);
  C(MCDoAction(mc,43,NULL)==unimpErr);goto done;
 }
 if(strcmp(argv[2],"palindrome")){printf("PHASE start\n");StartMovie(m);err=GetMoviesError();printf("START error=%d rate=%ld\n",err,(long)GetMovieRate(m));C(!err);if(err)goto done;}
 if(!strcmp(argv[2],"play")){
  pump(m,3400);TimeValue time=GetMovieTime(m,NULL);printf("TIME after_play=%ld scale=%ld\n",(long)time,(long)GetMovieTimeScale(m));C(time>1500);C(IsMovieDone(m));
 }else if(!strcmp(argv[2],"transport")){
  pump(m,650);StopMovie(m);err=GetMoviesError();C(!err);TimeValue held=GetMovieTime(m,NULL);printf("PHASE stopped time=%ld\n",(long)held);pump(m,300);C(GetMovieTime(m,NULL)==held);
  printf("PHASE seek\n");SetMovieTimeValue(m,900);C(GetMoviesError()==0);C(GetMovieTime(m,NULL)==900);StartMovie(m);C(GetMoviesError()==0);pump(m,650);
  StopMovie(m);C(GetMoviesError()==0);printf("PHASE loop\n");SetMovieActiveSegment(m,300,300);SetMovieTimeValue(m,300);C(GetMoviesError()==0);C(MCDoAction(mc,mcActionSetLooping,(void*)1)==0);StartMovie(m);C(GetMoviesError()==0);pump(m,1800);C(GetMovieTime(m,NULL)>=300&&GetMovieTime(m,NULL)<600);C(GetMovieRate(m)>0);
 }else if(!strcmp(argv[2],"palindrome")){
  StopMovie(m);SetMovieActiveSegment(m,300,300);SetMovieTimeValue(m,300);
  C(MCDoAction(mc,mcActionSetLooping,(void*)1)==0);C(MCDoAction(mc,mcActionSetLoopIsPalindrome,(void*)1)==0);
  Boolean b=0;C(MCDoAction(mc,mcActionGetLoopIsPalindrome,&b)==0&&b);StartMovie(m);C(GetMoviesError()==0);
  pump(m,1800);TimeValue t=GetMovieTime(m,NULL);printf("PALINDROME time=%ld rate=%ld\n",(long)t,(long)GetMovieRate(m));C(t>=300&&t<=600);C(GetMovieRate(m)!=0);
  C(MCDoAction(mc,43,NULL)==unimpErr);
 }
done:
 if(m){printf("PHASE dispose\n");StopMovie(m);if(mc)DisposeMovieController(mc);DisposeMovie(m);}if(ref>=0)CloseMovieFile(ref);ExitMovies();printf("QT_UP19_PCM checks=%u failures=%u\n",checks,failures);return failures?1:0;
}
