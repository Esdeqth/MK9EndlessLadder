#ifndef ARENA_PLAN_H
#define ARENA_PLAN_H
/* Stock ladder list verified in MKKE.exe, 0xDEF5E8 (26 pointers).
   Do not inject arbitrary asset IDs or alter the game's list. */
static const char* const ladder_arenas[]={
 "bgnd_pit","bgnd_challengetower","bgnd_rooftopdawn","bgnd_armory",
 "bgnd_belltower","bgnd_rooftopday","bgnd_stgardens","bgnd_stgardensn",
 "bgnd_soulchamber","bgnd_deadpool","bgnd_fleshpits","bgnd_goroslair",
 "bgnd_graveyard","bgnd_hell","bgnd_kahnscoliseum","bgnd_livingforest",
 "bgnd_skthrone","bgnd_temple","bgnd_subway","bgnd_courtyard",
 "bgnd_courtyardn","bgnd_desert","bgnd_street","bgnd_wastelands",
 "bgnd_pitday","bgnd_rooftopdusk"
};
/* Called after the boss planner. Use only installed stock assets; don't
   overwrite a boss arena. Prevent an immediate repeat where possible. */
static U32 randomize_ordinary_stages(const U8* snapshot,U8 stages[6][64],const U32 kinds[6]){
 U32 pool[26],n=0,changed_count=0;
 if(!boss_stage_ready)return 0;
 for(U32 i=0;i<sizeof(ladder_arenas)/sizeof(ladder_arenas[0]);i++){
  const char* id=ladder_arenas[i];int reserved=0;
  for(U32 b=7;b<10;b++)if(field_matches(snapshot+0xd0+b*0xc0,id))reserved=1;
  if(!reserved&&base_exists(id))pool[n++]=i;
 }
 if(n<2)return 0;
 const U8* previous=snapshot+0xd0+6*0xc0;
 for(U32 k=0;k<6;k++){
  if(!kinds[k]){
   U32 choices[26],count=0;
   for(U32 i=0;i<n;i++){
    const char* id=ladder_arenas[pool[i]];
    if(!field_matches(previous,id)&&!(k<5&&kinds[k+1]&&field_matches(stages[k+1],id)))choices[count++]=pool[i];
   }
   if(count){const char* id=ladder_arenas[choices[pick(count)]];for(U32 i=0;i<64;i++)stages[k][i]=0;*add((char*)stages[k],id)=0;changed_count++;}
  }
  previous=stages[k];
 }
 return changed_count;
}
#endif
