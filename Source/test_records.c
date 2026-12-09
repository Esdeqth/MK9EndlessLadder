#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t U32;
#include "record_model.h"
#include "stats_gate.h"
int main(void){
 U32 n=0,count=0,best=0;
 char s[32];
 for(U32 i=0;i<100000;i++){
  record_decimal(s,i);assert(record_parse(s,&n)&&n==i);best=record_best(best,i);assert(best==i);assert(record_result_valid(i,i+1));count+=3;
 }
 assert(record_best(best,3)==best);assert(record_best(best,RECORD_LIMIT+1)==best);
 assert(record_parse("999999990",&n)&&n==RECORD_LIMIT);
 const char* invalid[]={"","-1","+1","1000000000","999999991","4294967296","1x"," 1","1 ","0000000000"};
 for(U32 i=0;i<sizeof(invalid)/sizeof(invalid[0]);i++){assert(!record_parse(invalid[i],&n));count++;}
 assert(!record_result_valid(5,5));assert(!record_result_valid(RECORD_LIMIT+1,RECORD_LIMIT+2));
 U32 g=0xc123000,ip=g+STATS_LABEL_DELTA,c[8]={0x459910,0,0x00330002,0x30,0xc,0x4589d0,4,0x00330002};
 for(U32 mode=0;mode<5;mode++)for(U32 idx=0;idx<4;idx++){
  assert(stats_return_target(mode,g,ip,ip+12,idx,c,0)==(mode==2&&idx==2?g-0x11e4+0x1cf0:0));count++;
 }
 for(U32 k=0;k<8;k++)for(U32 bit=0;bit<32;bit++){c[k]^=1u<<bit;assert(!stats_return_target(2,g,ip,ip+12,2,c,0));c[k]^=1u<<bit;count++;}
 assert(!stats_return_target(2,g,ip,ip+12,2,c,1));assert(!stats_return_target(2,g,ip,ip+16,2,c,0));
 printf("records/stat gate: %u checks, plus boundary assertions (pure model only)\n",count);return 0;
}
