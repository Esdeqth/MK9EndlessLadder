#ifndef LOSS_GATE_H
#define LOSS_GATE_H
/* All addresses derived from the supplied stock msg_boxes.mko / ladder.mko.
   OP_04C is already hooked; original opcode still runs. Only the exact
   AskToContinueFighting entry is redirected to its own normal return. */
#define LOSS_ASK_DELTA 0x1130UL /* 0x26b4 + 8 - 0x158c */
#define LOSS_LADDER_DELTA 0x2b50UL /* 0x3d2c + 8 - 0x11e4 */
#define LOSS_RESPONSE_OFFSET 0x80d4UL
static int loss_words(const U32* a,const U32* b,U32 n){for(U32 i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
static U32 loss_ask_gate(U32 mode,U32 g,U32 ip,U32 next,const U32* header,const U32* code,U32 end,const U32* no){
 static const U32 h[16]={1,0x638a9464,0x31,0x10,2,4,0,4,0x1cc,2,0x81d0,0x918,0x5a4,0xc0,0x1cc,0};
 static const U32 a[17]={0x459910,0,0x00a90002,0xc,0x80000001,0x458b00,0x10,0x00a90004,0xc,0xc,0x80d4,1,0x4596d0,0x14,0x00a90002,0x8d3b60,0xc};
 static const U32 n[19]={0x459910,0,0x00fc0002,0,0x80000001,0x458b00,0x10,0x00fc0004,0,0,0x80d4,1,0x4596d0,0x14,0x00fc0003,0x8e3ce0,0,0,0};
 if(mode!=2||g<0x1158c||g>0x7ff00000||ip!=g+LOSS_ASK_DELTA||next!=ip+12||end||!loss_words(header,h,16)||!loss_words(code,a,17)||!loss_words(no,n,19))return 0;
 return g-0x158c+0x28a8;
}
static int loss_ladder_gate(U32 mode,U32 g,U32 ip,U32 next,const U32* code,const U32* dest,const U32* menu){
 static const U32 a[33]={0x459910,0,0x00f40002,0x14,0x80000001,0x458b00,0x10,0x00f40004,0x14,0x14,0x80d4,1,0x4596d0,0x14,0x00f40002,0x8e3cb0,0x14,0x458ac0,0,0x00f40001,0x14,0x459bb0,5,0x00f40009,3,0x9a,0x14,0,0x22,1,0,2,0x48};
 /* Native call operands here can be resolved pointers, so validate the
    stable opcodes, line IDs and arguments, plus the actual menu strings. */
 static const U32 d[3]={0x4596d0,0x15,0x00fd0001};
 static const U32 m[3]={0x4596d0,0x15,0x00ff0003};
 return mode==2&&g>=0x111e4&&g<=0x7ff00000&&ip==g+LOSS_LADDER_DELTA&&next==ip+12&&loss_words(code,a,33)&&loss_words(dest,d,3)&&loss_words(menu,m,3);
}
#endif
