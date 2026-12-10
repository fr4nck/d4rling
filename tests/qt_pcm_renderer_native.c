/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "qt_pcm_renderer.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,failures;
#define C(x) do{++checks;if(!(x)){++failures;printf("FAIL %d %s\n",__LINE__,#x);}}while(0)
int main(void){
 const int16_t pcm[]={0,100,1000,200,2000,300,3000,400};int16_t out[64]={0};
 struct qt_pcm_transport t={pcm,4,0,65536,0,0};C(qt_pcm_render(&t,out,8)==4);C(!memcmp(out,pcm,sizeof(pcm)));
 t=(struct qt_pcm_transport){pcm,4,3*65536,-65536,0,0};C(qt_pcm_render(&t,out,8)==4);
 const int16_t reversed[]={3000,400,2000,300,1000,200,0,100};C(!memcmp(out,reversed,sizeof(reversed)));
 t=(struct qt_pcm_transport){pcm,4,0,32768,0,0};C(qt_pcm_render(&t,out,8)==8);
 const int16_t half[]={0,100,500,150,1000,200,1500,250,2000,300,2500,350,3000,400,3000,400};C(!memcmp(out,half,sizeof(half)));
 t=(struct qt_pcm_transport){pcm,4,2*65536,65536,1,0};C(qt_pcm_render(&t,out,8)==8);
 const int16_t loop[]={2000,300,3000,400,0,100,1000,200,2000,300,3000,400,0,100,1000,200};C(!memcmp(out,loop,sizeof(loop)));
 t=(struct qt_pcm_transport){pcm,4,0,65536,1,1};C(qt_pcm_render(&t,out,9)==9);
 const int16_t palindrome[]={0,100,1000,200,2000,300,3000,400,2000,300,1000,200,0,100,1000,200,2000,300};C(!memcmp(out,palindrome,sizeof(palindrome)));
 t=(struct qt_pcm_transport){pcm,4,0,-65536,1,1};C(qt_pcm_render(&t,out,9)==9);C(!memcmp(out,palindrome,sizeof(palindrome)));
 t.frames=0;C(qt_pcm_render(&t,out,9)==0);t.frames=1;t.phase=0;C(qt_pcm_render(&t,out,9)==9);
 for(unsigned i=0;i<9;i++)C(out[2*i]==0&&out[2*i+1]==100);
 printf("QT_PCM_RENDERER checks=%u failures=%u\n",checks,failures);return failures?1:0;
}
