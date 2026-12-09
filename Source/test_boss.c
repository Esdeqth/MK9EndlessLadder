#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t U32;typedef uint8_t U8;
#include "swap_gate.h"
#include "boss_gate.h"
static U8 ordinary_stages[6][64];static U32 boss_stage_ready;
static unsigned goro=1,kintaro=1,coin=0,refused=0;
static int base_exists(const char* id){return !strcmp(id,"CHAR_Goro")?goro:kintaro;}
static U32 pick(U32 n){return coin++%n;}
static void msg(const char* s){(void)s;refused++;}
static char* add(char* p,const char* s){while(*s)*p++=*s++;return p;}
#include "boss_plan.h"
static U8* name_at(U8* r,U32 i){return r+0x110+i*0xc0;}
static U8* stage_at(U8* r,U32 i){return r+0xd0+i*0xc0;}
int main(void){
 U8 r[0x850]={0},next[6][64],stages[6][64];U32 kinds[6],counts[4]={0};
 for(U32 i=0;i<7;i++){sprintf((char*)stage_at(r,i),"BGND_Original%u",i);strcpy((char*)name_at(r,i),"CHAR_Scorpion");}
 strcpy((char*)name_at(r,7),"CHAR_Shangtsung_b");strcpy((char*)name_at(r,8),"CHAR_Goro");strcpy((char*)name_at(r,9),"CHAR_shaokahn");
 strcpy((char*)stage_at(r,7),"BGND_ExampleShang");strcpy((char*)stage_at(r,8),"BGND_GorosLair");strcpy((char*)stage_at(r,9),"BGND_KahnsColiseum");
 assert(prepare_stages(r));assert(!boss_kind(0));
 unsigned n=0,mini_a=0,mini_b=0;
 for(U32 wins=6;wins<30006;wins+=6){
  for(U32 k=0;k<6;k++){memset(next[k],0,64);strcpy((char*)next[k],"CHAR_Jade_D");}
  plan_boss_block(r,next,stages,kinds,wins);
  for(U32 k=0;k<6;k++){U32 fight=wins+2+k;U32 expect=fight%30==0?3:fight%30==10?1:fight%30==20?2:0;
   assert(kinds[k]==expect);counts[expect]++;n++;
   if(expect){assert(boss_template_valid(expect,next[k],stages[k]));assert(!memcmp(stages[k],stage_at(r,boss_slot(expect)),64));if(expect==2){mini_a+=field_matches(next[k],"CHAR_Goro");mini_b+=field_matches(next[k],"CHAR_Kintaro");}}
   else {assert(field_matches(next[k],"CHAR_Jade_D"));char tmp[64];sprintf(tmp,"BGND_Original%u",k+1);assert(field_matches(stages[k],tmp));}
   copy64(stage_at(r,k+1),stages[k]);copy64(name_at(r,k+1),next[k]);
  }
 }
 assert(counts[1]==1000&&counts[2]==1000&&counts[3]==1000&&mini_a==500&&mini_b==500);
 assert(field_matches(name_at(r,7),"CHAR_Shangtsung_b"));assert(field_matches(name_at(r,8),"CHAR_Goro"));assert(field_matches(name_at(r,9),"CHAR_shaokahn"));
 assert(!strcmp(mini_boss_id(1,0,1),"CHAR_Goro"));assert(!strcmp(mini_boss_id(0,1,0),"CHAR_Kintaro"));assert(!mini_boss_id(0,0,0));
 memset(stage_at(r,7),0,64);for(U32 k=0;k<6;k++){memset(next[k],0,64);strcpy((char*)next[k],"CHAR_Jade_D");}plan_boss_block(r,next,stages,kinds,6);assert(!kinds[2]&&field_matches(next[2],"CHAR_Jade_D")&&refused==1);
 boss_stage_ready=0;memset(stage_at(r,1),0,64);assert(!prepare_stages(r));
 printf("%u scheduled fights, %u of each boss type; mini-boss split %u/%u; stage restoration and refusal checks passed\n",n,counts[1],mini_a,mini_b);
}
