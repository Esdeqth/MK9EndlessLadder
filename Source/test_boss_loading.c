#include <assert.h>
#include <stdint.h>
#include <string.h>
typedef uint32_t U32;
#include "boss_loading_gate.h"
int main(void){
 U32 g=0x10000000,ip=g+BOSS_LOADING_SITE,next=g+BOSS_LOADING_NEXT;
 U32 words[sizeof(boss_loading_words)/sizeof(U32)]; memcpy(words,boss_loading_words,sizeof(words));
 for(U32 pos=0;pos<7;pos++){
  assert(boss_loading_gate(2,0,2,pos,pos,g,ip,next,words)==g+BOSS_LOADING_TARGET);
  assert(boss_loading_gate(2,0,3,pos,pos,g,ip,next,words)==g+BOSS_LOADING_TARGET);
  assert(!boss_loading_gate(2,0,0,pos,pos,g,ip,next,words));
  assert(!boss_loading_gate(2,0,1,pos,pos,g,ip,next,words));
  assert(!boss_loading_gate(1,0,3,pos,pos,g,ip,next,words));
  assert(!boss_loading_gate(2,1,3,pos,pos,g,ip,next,words));
  assert(!boss_loading_gate(2,0,3,pos,pos+1,g,ip,next,words));
 }
 assert(!boss_loading_gate(2,0,3,7,7,g,ip,next,words));
 assert(!boss_loading_gate(2,0,3,0,0,g,ip+4,next,words));
 assert(!boss_loading_gate(2,0,3,0,0,g,ip,next+4,words));
 for(U32 i=0;i<sizeof(words)/sizeof(U32);i++){words[i]^=1;assert(!boss_loading_gate(2,0,3,0,0,g,ip,next,words));words[i]^=1;}
 return 0;
}
