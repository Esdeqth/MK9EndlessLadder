#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t U32; typedef uint8_t U8;
#include "test_floor_model.h"
#include "swap_gate.h"
#include "boss_gate.h"
static U32 boss_stage_ready;
static U8 ordinary_stages[6][64];
static void msg(const char*s){(void)s;}
static char* add(char*p,const char*s){while(*s)*p++=*s++;return p;}
static int base_exists(const char*s){(void)s;return 1;}
static U32 pick(U32 n){return n-1;}
#define FLOOR_NUMBER(n) test_floor(n)
#include "boss_plan.h"
#include "visual_plan.h"
static U8 game[0x850];
static U8* name(U32 i){return game+0x110+i*0xc0;}
static U8* stage(U32 i){return game+0xd0+i*0xc0;}
int main(void){
 for(U32 i=0;i<10;i++){sprintf((char*)name(i),"CHAR_Ordinary%u",i);sprintf((char*)stage(i),"BGND_Stage%u",i);}
 strcpy((char*)name(7),"CHAR_Shangtsung_b");strcpy((char*)name(8),"CHAR_Goro");strcpy((char*)name(9),"CHAR_shaokahn");
 U8 old[sizeof(game)];memcpy(old,game,sizeof(game));
 assert(test_active_offset()==0&&test_floor(1)==1&&live_slot(0)==0&&view_start(0)==0);
 assert(prepare_stages(game));assert(!memcmp(old,game,sizeof(game)));
 for(U32 wins=0;wins<100000;wins++){
  assert(test_floor(wins+1)==wins+1);assert(test_boss_count(test_active_offset(),wins)==wins/10);
  assert(live_slot(wins)<7);assert(boss_kind(test_floor(wins+1))==((wins+1)%10?0:(wins+1)%30==10?1:(wins+1)%30==20?2:3));
 }
 for(U32 wins=6;wins<1000;wins+=6){U8 n[6][64]={{0}},st[6][64];U32 k[6];for(U32 j=0;j<6;j++)strcpy((char*)n[j],"CHAR_Scorpion");plan_boss_block(game,n,st,k,wins);for(U32 j=0;j<6;j++){assert(k[j]==boss_kind(test_floor(wins+2+j)));if(k[j])assert(boss_template_valid(k[j],n[j],st[j]));else assert(!strcmp((char*)n[j],"CHAR_Scorpion"));}}
 assert(!memcmp(old,game,sizeof(game)));puts("floor 1; 100000 numbering/boss-count checks; 996 planned fights; stock roster preserved");
}
