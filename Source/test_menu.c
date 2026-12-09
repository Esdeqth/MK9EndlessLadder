#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
typedef uint32_t U32;
#include "menu_gate.h"
int main(void){
 const U32 t=0x0ff8a590,hook=0x50001000,repl[4]={0x400003a4,6,0x0fff0000,7};
 U32 orig[29]={0x459910,0,0x031e0002,0,0x400003a4,0x4589d0,4,0x031e0002,0,0xe,0x459910,0,0x031e0002,0,0x40000044,0x4589d0,4,0x031e0002,0,6,0x45c280,0x15,0x031e0005,8,t,6,t-0x360,0,0};
 U32 c[29]; unsigned tests=0;
 for(int mask=0;mask<4;mask++){
  memcpy(c,orig,sizeof(c));if(mask&1)c[24]=repl[2];if(mask&2)c[25]=7;
  assert(menu_code_gate(c,t,0,hook,repl)==(mask==0));assert(menu_code_gate(c,t,1,hook,repl)==(mask==3));assert(menu_code_gate(c,t,2,hook,repl));tests+=3;
  for(int j=0;j<29;j++){U32 old=c[j];c[j]=0xdeadbeef;assert(!menu_code_gate(c,t,2,hook,repl));c[j]=old;tests++;}
  c[19]=7;assert(!menu_code_gate(c,t,2,hook,repl));c[19]=6;tests++;
  c[4]=0x40065e14;assert(!menu_code_gate(c,t,2,hook,repl));tests++;
 }
 /* Early unresolved call is rejected; late resolved call permits exactly two changes. */
 memcpy(c,orig,sizeof(c));c[24]=0x400003a4;c[26]=0x40000044;assert(!menu_code_gate(c,t,0,hook,repl));tests++;
 c[24]=t;assert(!menu_code_gate(c,t,0,hook,repl));tests++;
 c[26]=t-0x360;assert(menu_code_gate(c,t,0,hook,repl));tests++;
 c[24]=repl[2];c[25]=7;assert(menu_code_gate(c,t,1,hook,repl));tests++;
 assert(c[4]==orig[4]&&c[19]==orig[19]&&c[26]==orig[26]&&c[27]==0);tests++;
 /* Next VM entry overwrites computed table pointer with original: known mixed state. */
 c[24]=t;assert(menu_code_gate(c,t,2,hook,repl));assert(!menu_code_gate(c,t,1,hook,repl));tests+=2;
 c[25]=6;assert(menu_code_gate(c,t,0,hook,repl));tests++;
 printf("%u late-call signature and recovery checks passed\n",tests);return 0;
}
