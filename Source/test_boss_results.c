#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t U32;
#include "boss_results_gate.h"
int main(void){
 U32 h[16]={1,0x638a9464,0x6b,0x17,0x29,4,4,0x12,0x130,1,0x26af0,0x1984,0x1380,0x117,0x124,0xc};
 U32 c[10]={0x45c280,0x15,0x044a0002,0x4b,0x0d6f8000,0x459910,0,0x044d0002,0x38,0x80000001};
 U32 base=0x1d590000,fn[4]={0,0x54b7a654,base+0xa574,0x2628};
 U32 ip=base+BOSS_RESULTS_SITE+8,next=base+BOSS_RESULTS_SITE+20;
 assert(ip==base+0x38e4+BOSS_RESULTS_DELTA);
 assert(boss_results_gate(2,0,1,1,base,ip,next,h,c,fn,0x0d6f8000));
 unsigned n=0;
 for(U32 mode=0;mode<4;mode++)for(U32 phase=0;phase<4;phase++)for(U32 own=0;own<2;own++)for(U32 serial=0;serial<2;serial++){
  assert(boss_results_gate(mode,phase,own,serial,base,ip,next,h,c,fn,0x0d6f8000)==(mode==2&&!phase&&own&&serial));n++;
 }
 for(U32 i=0;i<16;i++)for(U32 bit=0;bit<32;bit++){h[i]^=1u<<bit;assert(!boss_results_gate(2,0,1,1,base,ip,next,h,c,fn,0x0d6f8000));h[i]^=1u<<bit;n++;}
 for(U32 i=0;i<10;i++)for(U32 bit=0;bit<32;bit++){c[i]^=1u<<bit;assert(!boss_results_gate(2,0,1,1,base,ip,next,h,c,fn,0x0d6f8000));c[i]^=1u<<bit;n++;}
 for(U32 i=1;i<4;i++)for(U32 bit=0;bit<32;bit++){fn[i]^=1u<<bit;assert(!boss_results_gate(2,0,1,1,base,ip,next,h,c,fn,0x0d6f8000));fn[i]^=1u<<bit;n++;}
 assert(!boss_results_gate(2,0,1,1,base,ip+4,next,h,c,fn,0x0d6f8000));assert(!boss_results_gate(2,0,1,1,base,ip,next+4,h,c,fn,0x0d6f8000));
 printf("%u boss results scope and signature mutation checks passed\n",n+2);return 0;
}
