#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t U32;
#include "stats_gate.h"
int main(void){
 U32 g=0xc123000,ip=g+PAUSE_STATS_LABEL_DELTA,c[8]={0x459910,0,0x00330002,0x30,0xc,0x4589d0,4,0x00330002},h[16];
 memcpy(h,pause_stats_header,sizeof(h));
 U32 dest=g-PAUSE_STATS_GLOBAL+PAUSE_STATS_RETURN;
 for(U32 m=0;m<5;m++)for(U32 i=0;i<4;i++)assert(pause_stats_return_target(m,g,ip,ip+12,i,c,0,h)==(m==2&&i==2?dest:0));
 for(U32 i=0;i<8;i++)for(U32 j=0;j<32;j++){c[i]^=1u<<j;assert(!pause_stats_return_target(2,g,ip,ip+12,2,c,0,h));c[i]^=1u<<j;}
 for(U32 i=0;i<16;i++)for(U32 j=0;j<32;j++){h[i]^=1u<<j;assert(!pause_stats_return_target(2,g,ip,ip+12,2,c,0,h));h[i]^=1u<<j;}
 assert(!pause_stats_return_target(2,g,ip,ip+16,2,c,0,h));
 assert(!pause_stats_return_target(2,g,ip,ip+12,2,c,1,h));
 assert(!pause_stats_return_target(2,g,g+STATS_LABEL_DELTA,g+STATS_LABEL_DELTA+12,2,c,0,h));
 assert(!stats_return_target(2,g,ip,ip+12,2,c,0));
 assert(!pause_stats_return_target(2,0x10000,0x10000+PAUSE_STATS_LABEL_DELTA,0x10000+PAUSE_STATS_LABEL_DELTA+12,2,c,0,h));
 puts("Pause statistics: mode, index, script header, opcode, return address checks passed (pure model only).");
 return 0;
}
