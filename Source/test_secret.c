#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t U32;
#include "secret_gate.h"
int main(void){
 U32 g=0xc123000,ip=g+SECRET_SITE,next=g+SECRET_NEXT,dest=g+SECRET_TARGET;
 U32 a[sizeof(secret_prefix_words)/sizeof(U32)],b[sizeof(secret_false_words)/sizeof(U32)];
 memcpy(a,secret_prefix_words,sizeof(a));memcpy(b,secret_false_words,sizeof(b));
 assert(g+SECRET_PREFIX+sizeof(a)+a[sizeof(a)/sizeof(U32)-1]*4==dest);
 assert(b[0]==0x458a00&&b[3]==0x14&&b[4]==0&&b[5]==0x458ae0);
 for(U32 m=0;m<5;m++)for(U32 owned=0;owned<2;owned++)for(U32 same=0;same<2;same++)for(U32 phase=0;phase<3;phase++)
  assert(secret_skip_target(m,owned,same,phase,g,ip,next,a,b)==(m==2&&owned&&same&&!phase?dest:0));
 assert(!secret_skip_target(2,1,1,0,g,ip+4,next,a,b));
 assert(!secret_skip_target(2,1,1,0,g,ip,next+4,a,b));
 for(U32 i=0;i<sizeof(a)/sizeof(U32);i++)for(U32 j=0;j<32;j++){a[i]^=1u<<j;assert(!secret_skip_target(2,1,1,0,g,ip,next,a,b));a[i]^=1u<<j;}
 for(U32 i=0;i<sizeof(b)/sizeof(U32);i++)for(U32 j=0;j<32;j++){b[i]^=1u<<j;assert(!secret_skip_target(2,1,1,0,g,ip,next,a,b));b[i]^=1u<<j;}
 puts("Secret fight: stock false branch, mode/session and signature tests passed.");
}
