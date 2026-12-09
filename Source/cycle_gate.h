#ifndef CYCLE_GATE_H
#define CYCLE_GATE_H
/* Retain the game's first seven ordinary fights. Refill slots 1..6 on
   each later boundary, keeping slot 0 and all three boss slots untouched. */
static U32 cycle_action(U32 mode,U32 pos,U32 started,U32 expected,U32 fault){
 if(mode!=2||fault||pos>6||(!started&&pos!=0)||(started&&pos!=expected))return 0;
 return pos==6?2:1;
}
static U32 cycle_next(U32 pos){return pos==6?1:pos+1;}
static int advance_native_gate(const U8 p[16]){
 static const U8 orig[16]={0x8b,0x15,0xf4,0x9d,0xe3,0x00,0x8b,0x42,0x3c,0x8b,0x40,0x08,0x85,0xc0,0x79,0x29};
 for(int i=0;i<16;i++)if(p[i]!=orig[i])return 0;return 1;
}
static void make_advance_patch(U8 p[8],U32 site,U32 dest){
 U32 rel=dest-site-5;p[0]=0xe9;for(int i=0;i<4;i++)p[1+i]=(U8)(rel>>(8*i));p[5]=0x90;p[6]=0x8b;p[7]=0x42;
}
#endif
