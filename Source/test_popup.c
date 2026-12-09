#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t U32;
#include "popup_gate.h"
int main(void){
 U32 a[8]={0x45c280,0x15,0x024a0001,0x21,0x458ac0,0,0x024a0001,0x5c};
 U32 b[4]={0x459690,1,0x024a0001,0x34},e[4]={0x4596b0,1,0x024a0001,0xb4};
 U32 d[8]={0x45c280,0x15,0x02510001,0x22,0x458ac0,0,0x02510001,0x5c};
 U32 *parts[]={a,b,e,d},lens[]={8,4,4,8},count=0;
 for(U32 v=1;v<=2;v++){
  U32 g=0x0ae00000+(v==1?0x76c8:0x76fa),ip=g+(v==1?0xab68:0xacd0),next=ip+8,target=ip-8+0x1e0;
  for(U32 m=0;m<4;m++){assert(popup_target(m,v,g,ip,next,a,b,e,d)==(m==2?target:0));count++;}
  for(U32 i=0;i<4;i++){assert(!popup_target(2,v,g,ip+i+1,next,a,b,e,d));assert(!popup_target(2,v,g,ip,next+i+1,a,b,e,d));count+=2;}
  for(U32 p=0;p<4;p++)for(U32 j=0;j<lens[p];j++)for(U32 k=0;k<32;k++){parts[p][j]^=1u<<k;assert(!popup_target(2,v,g,ip,next,a,b,e,d));parts[p][j]^=1u<<k;count++;}
  assert(target==ip-8+0x100+16+b[3]*4);count++;
 }
 printf("popup gate: %u checks passed\n",count);return 0;
}
