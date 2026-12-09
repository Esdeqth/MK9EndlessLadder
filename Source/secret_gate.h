#ifndef SECRET_GATE_H
#define SECRET_GATE_H
/* Stock ladder.mko p_ladder_loop: skip bgnd_insert_secret_fight and
   take its existing false-result branch. No global secret conditions edited. */
#define SECRET_SITE 0x23a4UL
#define SECRET_NEXT 0x23b0UL
#define SECRET_TARGET 0x24fcUL
#define SECRET_PREFIX 0x239cUL
static const U32 secret_prefix_words[]={
 0x459910,0x0,0xd60002,0x14,0x80000001,0x458b00,0x18,
 0xd60004,0x14,0x14,0x1c,0x1,0x458b00,0x18,
 0xd60004,0x14,0x14,0x854,0x1,0x459240,0x10,
 0xd60003,0x14,0x14,0x0,0x4590a0,0x10,0xd60003,
 0x14,0x14,0x0,0x459690,0x1,0xd60001,0x35
};
static const U32 secret_false_words[]={
 0x458a00,0x4,0xd60002,0x14,0x0,0x458ae0,0x0,
 0xd60001,0x14,0x459690,0x1,0xd60001,0x164
};
static U32 secret_skip_target(U32 mode,U32 owned,U32 same_session,U32 phase,U32 g,U32 ip,U32 next,const U32* prefix,const U32* tail){
 if(mode!=2||!owned||!same_session||phase||g<0x111e4||g>0x7ff00000||ip!=g+SECRET_SITE||next!=g+SECRET_NEXT)return 0;
 for(U32 i=0;i<sizeof(secret_prefix_words)/sizeof(U32);i++)if(prefix[i]!=secret_prefix_words[i])return 0;
 for(U32 i=0;i<sizeof(secret_false_words)/sizeof(U32);i++)if(tail[i]!=secret_false_words[i])return 0;
 return g+SECRET_TARGET;
}
#endif
