#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t U32;typedef uint8_t U8;
#include "swap_gate.h"
#include "boss_gate.h"
static U8 ordinary_stages[6][64];static U32 boss_stage_ready=1;
static U32 state=12345,installed=26;
static U32 pick(U32 n){state^=state<<13;state^=state>>17;state^=state<<5;return state%n;}
static char* add(char* p,const char* s){while(*s)*p++=*s++;return p;}
static int base_exists(const char* id);
#include "arena_plan.h"
static int base_exists(const char* id){for(U32 i=0;i<installed;i++)if(!strcmp(id,ladder_arenas[i]))return 1;return 0;}
static U8* stage_at(U8* r,U32 i){return r+0xd0+i*0xc0;}
int main(void){
 U8 r[0x850]={0},stages[6][64],before[6][64];U32 kinds[6],normal=0,bosses=0,seen=0;
 strcpy((char*)stage_at(r,6),"bgnd_pit");strcpy((char*)stage_at(r,7),"bgnd_fleshpits");strcpy((char*)stage_at(r,8),"bgnd_goroslair");strcpy((char*)stage_at(r,9),"bgnd_kahnscoliseum");
 for(U32 wins=7;wins<30007;wins+=6){
  memset(stages,0,sizeof(stages));for(U32 k=0;k<6;k++){kinds[k]=boss_kind(wins+1+k);strcpy((char*)stages[k],kinds[k]?(char*)stage_at(r,boss_slot(kinds[k])):"bgnd_pit");}
  memcpy(before,stages,sizeof(before));U32 n=randomize_ordinary_stages(r,stages,kinds),expected=0;
  for(U32 k=0;k<6;k++){if(kinds[k]){assert(!memcmp(before[k],stages[k],64));bosses++;}else{assert(valid_stage(stages[k]));assert(!field_matches(stages[k],(char*)(k?stages[k-1]:stage_at(r,6))));U32 i;for(i=0;i<26;i++)if(field_matches(stages[k],ladder_arenas[i]))break;assert(i<26&&i!=10&&i!=11&&i!=14);seen|=1U<<i;normal++;expected++;}}
  assert(n==expected);memcpy(stage_at(r,6),stages[5],64);
 }
 assert(normal==27000&&bosses==3000);assert(__builtin_popcount(seen)==23);
 memset(stages,0,sizeof(stages));memcpy(before,stages,sizeof(before));installed=1;assert(!randomize_ordinary_stages(r,stages,kinds)&&!memcmp(before,stages,sizeof(before)));installed=26;boss_stage_ready=0;assert(!randomize_ordinary_stages(r,stages,kinds));
 printf("%u normal fights, %u bosses unchanged; %u stock arenas used; no immediate repeats; fallback verified\n",normal,bosses,__builtin_popcount(seen));
}
