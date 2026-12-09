#ifndef BOSS_RESULTS_GATE_H
#define BOSS_RESULTS_GATE_H
/* round_over -> show_ladder_end_stats (function index 0x4b).
   VM has already set next IP to the following OP_04C before OP_03E runs.
   Skip this one void call, not the callee or other calls to it. */
#define BOSS_RESULTS_DELTA 0x81b4UL
#define BOSS_RESULTS_SITE 0xba90UL
static int boss_results_gate(U32 mode,U32 phase,U32 owned,U32 serial_match,U32 base,U32 ip,U32 next,const U32* h,const U32* c,const U32* fn,U32 player){
 static const U32 header[16]={1,0x638a9464,0x6b,0x17,0x29,4,4,0x12,0x130,1,0x26af0,0x1984,0x1380,0x117,0x124,0xc};
 static const U32 expected[10]={0x45c280,0x15,0x044a0002,0x4b,0xdeadbeef,0x459910,0,0x044d0002,0x38,0x80000001};
 if(mode!=2||phase||!owned||!serial_match||base<0x10000||base>0x7ffc0000||ip!=base+BOSS_RESULTS_SITE+8||next!=base+BOSS_RESULTS_SITE+20)return 0;
 if(player<0x10000||player>=0x80000000UL||c[4]!=player)return 0;
 if(fn[1]!=0x54b7a654||fn[2]!=base+0xa574||fn[3]!=0x2628)return 0;
 for(U32 i=0;i<16;i++)if(h[i]!=header[i])return 0;
 for(U32 i=0;i<10;i++)if(i!=4&&c[i]!=expected[i])return 0;
 return 1;
}
#endif
