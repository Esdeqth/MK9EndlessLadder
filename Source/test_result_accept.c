#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t U32;
#include "result_accept_gate.h"
int main(void){
 U32 w[8]={0x458ae0,0,0x0f800001,0x6c,0x459690,1,0x0f800001,9};
 assert(result_accept_gate(w,0x458ae0));
 for(int i=0;i<8;i++){w[i]^=1;assert(!result_accept_gate(w,0x458ae0));w[i]^=1;}
 assert(RESULT_WAIT_OFF+32+w[7]*4==RESULT_CLEANUP_OFF);
 U32 armed=0;
 assert(!result_accept_edge(&armed,1,1,1));assert(!result_accept_edge(&armed,1,1,1));
 assert(!result_accept_edge(&armed,1,0,1));assert(result_accept_edge(&armed,1,1,1));assert(!result_accept_edge(&armed,1,1,1));
 assert(!result_accept_edge(&armed,1,0,1));assert(!result_accept_edge(&armed,1,1,0));assert(!result_accept_edge(&armed,1,1,1));
 assert(!result_accept_edge(&armed,2,0,1));assert(result_accept_edge(&armed,2,2,1));
 assert(!result_accept_edge(&armed,2,0,1));assert(!result_accept_edge(&armed,0,0,1));assert(!result_accept_edge(&armed,2,2,1));
 U32 n=0;for(U32 a=0;a<32;a++)for(U32 avail=0;avail<32;avail++)for(U32 down=0;down<32;down++)for(int fg=0;fg<2;fg++){
  U32 z=a;int r=result_accept_edge(&z,avail,down,fg);assert(r==!!(fg&&(a&avail&down)));assert(z==(fg?(avail&~down):0));n++;
 }
 printf("%u input states and 23 directed checks passed\n",n);return 0;
}
