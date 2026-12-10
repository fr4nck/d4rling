/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "qt_wave_pcm.h"
#include <stdio.h>
static unsigned checks,failures;
#define C(x) do { ++checks;if(!(x)){++failures;printf("FAIL %d %s\n",__LINE__,#x);} } while(0)
static void p16(unsigned char*p,unsigned v){p[0]=v;p[1]=v>>8;}
static void p32(unsigned char*p,unsigned v){p16(p,v);p16(p+2,v>>16);}
int main(void){
 unsigned char b[304]={0};memcpy(b,"RIFF",4);p32(b+4,292);memcpy(b+8,"WAVEfmt ",8);
 p32(b+16,16);p16(b+20,1);p16(b+22,1);p32(b+24,48000);p32(b+28,48000);p16(b+32,1);p16(b+34,8);memcpy(b+36,"data",4);p32(b+40,256);
 struct qt_wave_pcm r,unchanged;memset(&r,0x55,sizeof(r));unchanged=r;
 for(size_t n=0;n<300;n++){C(qt_wave_read(b,n,&r)!=0);C(!memcmp(&r,&unchanged,sizeof(r)));}
 C(qt_wave_read(b,300,&r)==0);C(r.frames==256 && r.bytes==256 && r.bits==8 && r.rate==48000 && r.samples==b+44);
 p16(b+22,2);p16(b+32,4);p16(b+34,16);p32(b+28,192000);C(qt_wave_read(b,300,&r)==0);C(r.frames==64 && r.channels==2);
 p16(b+32,3);C(qt_wave_read(b,300,&r)==QT_WAVE_BAD);p16(b+32,4);
 p32(b+28,1);C(qt_wave_read(b,300,&r)==QT_WAVE_BAD);p32(b+28,192000);
 p16(b+20,7);C(qt_wave_read(b,300,&r)==QT_WAVE_UNSUPPORTED);p16(b+20,1);
 p32(b+4,0xffffffff);C(qt_wave_read(b,300,&r)==QT_WAVE_BAD);p32(b+4,292);
 p32(b+40,257);C(qt_wave_read(b,300,&r)==QT_WAVE_BAD);p32(b+40,256);
 memcpy(b+36,"fmt ",4);C(qt_wave_read(b,300,&r)==QT_WAVE_UNSUPPORTED);memcpy(b+36,"data",4);
 C(qt_wave_read(NULL,0,&r)==QT_WAVE_NOT_WAVE);C(qt_wave_read(b,300,NULL)==QT_WAVE_NOT_WAVE);
 /* Odd unknown chunk, including its mandatory pad, ahead of fmt/data. */
 unsigned char padded[310]={0};memcpy(padded,b,12);p32(padded+4,302);memcpy(padded+12,"JUNK",4);p32(padded+16,1);padded[20]=5;memcpy(padded+22,b+12,288);
 C(qt_wave_read(padded,310,&r)==0);C(r.frames==64);
 printf("QT_WAVE_NATIVE checks=%u failures=%u\n",checks,failures);return failures?1:0;
}
