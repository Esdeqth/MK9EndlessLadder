#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t U32;typedef uint8_t U8;
static int equal(const U8*a,const U8*b,U32 n){return !memcmp(a,b,n);}
static char* add(char*p,const char*s){while(*s)*p++=*s++;return p;}
#include "eligible_roster.h"
#define EXT_MODEL_ONLY
#include "intro_extension.h"
#include "visual_plan.h"
int main(void){
 char out[80],expected[80];const char* label;U8 id[64];unsigned count=0;
 assert(sizeof(ext_names)/sizeof(ext_names[0])==sizeof(eligible)/sizeof(eligible[0]));
 for(U32 i=0;i<sizeof(eligible)/sizeof(eligible[0]);i++){
  const char*s=eligible[i].id;snprintf(expected,sizeof(expected),"#%s_ui.ladder",s+5);
  for(int c=0;c<=26;c++){
   memset(id,0,sizeof(id));if(c)snprintf((char*)id,sizeof(id),"%s_%c",s,'A'+c-1);else strcpy((char*)id,s);
   assert(ext_portrait(id,out,&label));assert(!strcmp(out,expected));assert(label==ext_names[i]);count++;
  }
  memset(id,0,sizeof(id));snprintf((char*)id,sizeof(id),"%s_1",s);assert(!ext_portrait(id,out,&label));count++;
  memset(id,0,sizeof(id));snprintf((char*)id,sizeof(id),"%s_AB",s);assert(!ext_portrait(id,out,&label));count++;
 }
 memset(id,0,sizeof(id));strcpy((char*)id,"CHAR_Unknown");assert(!ext_portrait(id,out,&label));count++;
 for(U32 i=0;i<3;i++){U32 j=99;assert(view_source(0,10+i,&j)==3&&j==3+i);count++;}
 assert(ext_shift_logo(-360,217)==-1011);count++;
 for(int pitch=181;pitch<260;pitch++){assert(ext_shift_logo(-360,pitch)+3*pitch==-360);count++;}
 puts("Intro model: portrait/plan cases checked (not GFx runtime).");printf("Actual checks: %u\n",count);return 0;
}
