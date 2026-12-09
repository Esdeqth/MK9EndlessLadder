#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t U32;
#include "loss_gate.h"
int main(void){
 U32 h[16]={1,0x638a9464,0x31,0x10,2,4,0,4,0x1cc,2,0x81d0,0x918,0x5a4,0xc0,0x1cc,0};
 U32 a[17]={0x459910,0,0xa90002,0xc,0x80000001,0x458b00,0x10,0xa90004,0xc,0xc,0x80d4,1,0x4596d0,0x14,0xa90002,0x8d3b60,0xc};
 U32 n[19]={0x459910,0,0xfc0002,0,0x80000001,0x458b00,0x10,0xfc0004,0,0,0x80d4,1,0x4596d0,0x14,0xfc0003,0x8e3ce0,0,0,0};
 U32 c[33]={0x459910,0,0xf40002,0x14,0x80000001,0x458b00,0x10,0xf40004,0x14,0x14,0x80d4,1,0x4596d0,0x14,0xf40002,0x8e3cb0,0x14,0x458ac0,0,0xf40001,0x14,0x459bb0,5,0xf40009,3,0x9a,0x14,0,0x22,1,0,2,0x48};
 U32 d[3]={0x4596d0,0x15,0xfd0001},m[3]={0x4596d0,0x15,0xff0003};
 U32 b=0x0ae12340,g=b+0x158c,i=b+0x26b4+8,lg=b+0x11e4,li=b+0x3d2c+8,count=0;
 for(U32 mode=0;mode<5;mode++){
  assert(loss_ask_gate(mode,g,i,i+12,h,a,0,n)==(mode==2?b+0x28a8:0));
  assert(loss_ladder_gate(mode,lg,li,li+12,c,d,m)==(mode==2));count+=2;
 }
 assert(!loss_ask_gate(2,g,i+4,i+12,h,a,0,n));assert(!loss_ask_gate(2,g,i,i+16,h,a,0,n));assert(!loss_ask_gate(2,g,i,i+12,h,a,1,n));
 assert(!loss_ladder_gate(2,lg,li+4,li+12,c,d,m));assert(!loss_ladder_gate(2,lg,li,li+16,c,d,m));count+=5;
 U32 *ar[]={h,a,n,c,d,m},len[]={16,17,19,33,3,3};
 for(U32 x=0;x<6;x++)for(U32 j=0;j<len[x];j++)for(U32 bit=0;bit<32;bit++){
  ar[x][j]^=1u<<bit;
  if(x<3)assert(!loss_ask_gate(2,g,i,i+12,h,a,0,n));else assert(!loss_ladder_gate(2,lg,li,li+12,c,d,m));
  ar[x][j]^=1u<<bit;count++;
 }
 assert(0x3d2c+33*4+0x22*4==0x3e38);count++;
 printf("loss gate: %u checks passed (signature/branch model only)\n",count);return 0;
}
