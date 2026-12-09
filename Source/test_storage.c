#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t U32;
#include "storage_gate.h"
int main(void){
 U32 owner=0x0b000000,base=owner+0x80000;unsigned n=0;
 for(int embedded=0;embedded<2;embedded++){
  U32 b=embedded?base:owner;
  U32 offsets[]={0,0xa590,0xe788,0x160dc,0x12e54,0x1a220};U32 sizes[]={64,120,116,28,28,16};
  for(int i=0;i<6;i++){
   U32 a=b+offsets[i],start=a&~0xfffU,sz=0x1000;
   assert(storage_range(a,sizes[i],owner,start,sz,owner,0x1000,4));n++;
   assert(!storage_range(a,sizes[i],owner,start,sz,owner+0x10000,0x1000,4));n++;
   assert(!storage_range(a,sizes[i],owner,start,sz,owner,0x10000,4));n++;
   assert(!storage_range(a,sizes[i],owner,start,sz,owner,0x1000,2));n++;
   assert(!storage_range(a,sizes[i],owner,start,a-start+sizes[i]-1,owner,0x1000,4));n++;
  }
 }
 assert(!storage_range(0x1000,8,0x1000,0x2000,0x1000,0x1000,0x1000,4));n++;
 printf("%u storage range checks passed\n",n);
}
