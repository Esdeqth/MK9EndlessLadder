#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t U32; typedef uint8_t U8;
#include "cycle_gate.h"
int main(void){
 unsigned tests=0;for(U32 mode=0;mode<4;mode++)for(U32 pos=0;pos<11;pos++)for(U32 started=0;started<2;started++)for(U32 expected=0;expected<10;expected++)for(U32 fault=0;fault<2;fault++){
 U32 action=cycle_action(mode,pos,started,expected,fault);U32 want=0;if(mode==2&&!fault&&pos<=6&&((!started&&pos==0)||(started&&pos==expected)))want=pos==6?2:1;assert(action==want);tests++;}
 U32 pos=0,started=0,expected=0,wraps=0;
 for(U32 wins=1;wins<=10000;wins++){U32 action=cycle_action(2,pos,started,expected,0);assert(action);if(action==2){assert(wins==7+6*wraps);wraps++;}pos=expected=cycle_next(pos);started=1;assert(pos>=1&&pos<=6);tests++;}
 U8 orig[16]={0x8b,0x15,0xf4,0x9d,0xe3,0x00,0x8b,0x42,0x3c,0x8b,0x40,0x08,0x85,0xc0,0x79,0x29},patch[8];assert(advance_native_gate(orig));tests++;
 for(int i=0;i<16;i++){U8 x=orig[i];for(int j=0;j<256;j++)if(j!=x){orig[i]=(U8)j;assert(!advance_native_gate(orig));tests++;}orig[i]=x;}
 make_advance_patch(patch,0x459910,0x50001000);U32 rel=(U32)patch[1]|((U32)patch[2]<<8)|((U32)patch[3]<<16)|((U32)patch[4]<<24);assert(patch[0]==0xe9&&patch[5]==0x90&&patch[6]==orig[6]&&patch[7]==orig[7]&&0x459915+rel==0x50001000);tests++;
 assert(0x11e4+0x307c==0x4260);tests++;
 printf("%u cycle/state/native checks; 10000 simulated advances (%u refills)\n",tests,wraps);
}
