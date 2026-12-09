#ifndef BOSS_LOADING_GATE_H
#define BOSS_LOADING_GATE_H
/* ladder.mko: ladder_determine_if_showing_versus_screen.
   Stock position > 7 takes the assignment of zero (no VS portraits).
   The two branches begin with identical OP_04C operands. After the ordinary
   OP_04C has been dispatched, resume at the next stock boss instruction.
   No physical position, player, resource path or script bytes are changed. */
#define BOSS_LOADING_SITE 0x3464U
#define BOSS_LOADING_SIGNATURE 0x33c4U
#define BOSS_LOADING_NEXT 0x3470U
#define BOSS_LOADING_TARGET 0x3400U
static const U32 boss_loading_words[]={
  0x459060,0x10,0x1750003,0x0,0x0,0x7,
  0x459690,0x1,0x1750001,0x1c,
  0x459910,0x0,0x1760002,0x4,0x80000001,
  0x458b00,0x10,0x1760004,0x4,0x4,0x34d4,0x1,
  0x458b00,0x10,0x1760004,0x4,0x4,0xf1c,0x1,
  0x458a00,0x6,0x1760002,0x4,0x0,
  0x4596b0,0x1,0x1750001,0x18,
  0x459910,0x0,0x1780002,0x4,0x80000001,
  0x458b00,0x10,0x1780004,0x4,0x4,0x34d4,0x1,
  0x458b00,0x10,0x1780004,0x4,0x4,0xf1c,0x1,
  0x458a00,0x6,0x1780002,0x4,0x1
};
static U32 boss_loading_gate(U32 mode,U32 phase,U32 kind,U32 pos,U32 expected_pos,U32 g,U32 ip,U32 next,const U32 *words){
 if(mode!=2||phase||(kind!=2&&kind!=3)||pos>=7||pos!=expected_pos||g<0x111e4||g>0x7ff00000||ip!=g+BOSS_LOADING_SITE||next!=g+BOSS_LOADING_NEXT)return 0;
 for(U32 i=0;i<sizeof(boss_loading_words)/sizeof(boss_loading_words[0]);i++)if(words[i]!=boss_loading_words[i])return 0;
 return g+BOSS_LOADING_TARGET;
}
#endif
