#ifndef BOSS_PLAN_H
#define BOSS_PLAN_H
#ifndef FLOOR_NUMBER
#define FLOOR_NUMBER(n) (n)
#endif
static void copy64(U8* dst,const U8* src){for(U32 i=0;i<64;i++)dst[i]=src[i];}
static int prepare_stages(const U8* snapshot){
 if(boss_stage_ready)return 1;
 for(U32 k=0;k<6;k++)if(!valid_stage(snapshot+0xd0+(k+1)*0xc0))return 0;
 for(U32 k=0;k<6;k++)copy64(ordinary_stages[k],snapshot+0xd0+(k+1)*0xc0);
 boss_stage_ready=1;return 1;
}
static void plan_boss_block(const U8* snapshot,U8 next[6][64],U8 stages[6][64],U32 kinds[6],U32 wins){
 for(U32 k=0;k<6;k++){
  const U8* ordinary=boss_stage_ready?ordinary_stages[k]:snapshot+0xd0+(k+1)*0xc0;
  copy64(stages[k],ordinary);kinds[k]=0;
  U32 fight=FLOOR_NUMBER(wins+2+k),kind=boss_kind(fight);if(!kind)continue;
  U32 donor=boss_slot(kind);const U8* name=snapshot+0x110+donor*0xc0;const U8* stage=snapshot+0xd0+donor*0xc0;
  if(!boss_stage_ready||!boss_template_valid(kind,name,stage)){msg("ENDLESS_BOSS_PLAN_REFUSED: stage or stock template invalid; ordinary opponent retained.\r\n");continue;}
  copy64(next[k],name);
  if(kind==2){const char* id=mini_boss_id(base_exists("CHAR_Goro"),base_exists("CHAR_Kintaro"),pick(2));if(id){for(U32 i=0;i<64;i++)next[k][i]=0;*add((char*)next[k],id)=0;}}
  copy64(stages[k],stage);kinds[k]=kind;
 }
}
#endif
