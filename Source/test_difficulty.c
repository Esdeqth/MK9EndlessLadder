#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t U32;
#include "difficulty_gate.h"
int main(void){
 U32 h[2][16]={{1,0x638a9464,0xd2,0x36,0x11,4,0,0x25,0x1b08,0,0x5d92c,0x41d0,0x3d40,0x474,0x1b08,0},{1,0x638a9464,0xd2,0x36,0x11,4,0,0x25,0x1c70,0,0x5d92c,0x4202,0x3ea8,0x477,0x1c70,0}};
 U32 c[20]={0x45c280,0x15,0x0b190001,0x23,0x458ac0,0,0x0b190001,0x4c,0x4598b0,0,0x0b190002,0x4c,0x4c,0x458ae0,0,0x0b190001,0x4c,0x459690,1,0x0b190001};
 unsigned n=0;
 for(U32 i=0;i<10000;i++){assert(endless_level(i)==(i<5?0:i<10?1:i<15?2:i<20?3:4));n++;}assert(endless_level(UINT32_MAX)==4);n++;
 for(U32 v=0;v<2;v++){
 for(U32 m=0;m<4;m++)for(U32 d=0;d<7;d++)for(U32 g=0;g<2;g++){assert(difficulty_gate(m,g?GAMEINFO_ADDR:0,d,h[v],c)==(m==2&&d<=4&&g?v+1:0));n++;}
 for(int i=0;i<16;i++)for(int j=0;j<32;j++){h[v][i]^=1u<<j;assert(!difficulty_gate(2,GAMEINFO_ADDR,0,h[v],c));h[v][i]^=1u<<j;n++;}
 for(int i=0;i<20;i++)for(int j=0;j<32;j++){c[i]^=1u<<j;assert(!difficulty_gate(2,GAMEINFO_ADDR,0,h[v],c));c[i]^=1u<<j;n++;}}
 puts("Both PlayerSelect variants and progression passed");printf("%u checks\n",n);return 0;
}
