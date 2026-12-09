#ifndef STATS_GATE_H
#define STATS_GATE_H
#define STATS_LABEL_DELTA 0x9fcUL
#define PAUSE_STATS_GLOBAL 0x2668UL
#define PAUSE_STATS_LABEL_DELTA 0x16a8UL
#define PAUSE_STATS_RETURN 0x3e20UL
/* Original pause_menu.mko has its own copy of the label helper. */
static const U32 pause_stats_header[16]={1,0x638a9464,0x2a,0x43,0x11,4,0,4,0x760,3,0x12324,0x14cc,0x14ec,0x30c,0x760,0};
/* LadderScreen_SetLadderStatLabel, first OP_04C, index 2 only.
   Function has no return value and the stock ZERO terminator returns to caller. */
static U32 stats_return_target(U32 mode,U32 g,U32 ip,U32 next,U32 index,const U32 code[8],U32 end){
 static const U32 expected[8]={0x459910,0,0x00330002,0x30,0xc,0x4589d0,4,0x00330002};
 if(mode!=2||g<0x111e4||g>0x7ff00000||ip!=g+STATS_LABEL_DELTA||next!=ip+12||index!=2||end)return 0;
 for(U32 i=0;i<8;i++)if(code[i]!=expected[i])return 0;
 return g-0x11e4+0x1cf0;
}
/* Shared helper bytecode, separate script identity and return address. */
static U32 pause_stats_return_target(U32 mode,U32 g,U32 ip,U32 next,U32 index,const U32 code[8],U32 end,const U32 header[16]){
 static const U32 expected[8]={0x459910,0,0x00330002,0x30,0xc,0x4589d0,4,0x00330002};
 if(mode!=2||g<0x10000+PAUSE_STATS_GLOBAL||g>0x7ff00000||ip!=g+PAUSE_STATS_LABEL_DELTA||next!=ip+12||index!=2||end)return 0;
 for(U32 i=0;i<16;i++)if(header[i]!=pause_stats_header[i])return 0;
 for(U32 i=0;i<8;i++)if(code[i]!=expected[i])return 0;
 return g-PAUSE_STATS_GLOBAL+PAUSE_STATS_RETURN;
}
#endif
