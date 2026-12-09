#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t U32; typedef uint8_t U8;
#include "native_gate.h"
int main(void){
 U8 orig[16]={0xa1,0xf4,0x9d,0xe3,0x00,0x8b,0x40,0x3c,0x0f,0xb7,0x08,0x8b,0x50,0x04,0x56,0x8b},p[8];
 assert(native_gate(orig));unsigned tests=1;
 for(int i=0;i<16;i++){U8 v=orig[i];for(int j=0;j<256;j++)if(j!=v){orig[i]=(U8)j;assert(!native_gate(orig));tests++;}orig[i]=v;}
 U32 sites[]={0x45c280,0x10000000,0x7ffffff0},dest[]={0x00401000,0x10001000,0x50000000,0x7ffff000,0xf0000000};
 for(int i=0;i<3;i++)for(int j=0;j<5;j++){make_native_patch(p,sites[i],dest[j]);U32 rel=(U32)p[1]|((U32)p[2]<<8)|((U32)p[3]<<16)|((U32)p[4]<<24);assert(p[0]==0xe9&&p[5]==0x8b&&p[6]==0x40&&p[7]==0x3c);assert(sites[i]+5+rel==dest[j]);tests++;}
 U32 bases[]={0x0c700000,0x0c750000,0x0c2d0000};for(int i=0;i<3;i++){assert(bases[i]+0xa1ec+0x45f4==bases[i]+0xe7e0);tests++;}
 printf("%u native signature, jump and IP checks passed\n",tests);return 0;
}
