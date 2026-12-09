#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t U32; typedef uint8_t U8;
#include "swap_gate.h"
static U32 GetTickCount(void){return 123456;}
static int missing_all;
static U32 GetFileAttributesA(const char* path){if(missing_all)return 0xffffffffU; if(strstr(path,"_B.xxx"))return 0xffffffffU;return 0;}
static U32 GetPrivateProfileStringA(const char*a,const char*b,const char*c,char*d,U32 n,const char*f){(void)a;(void)b;(void)f;snprintf(d,n,"%s",c);return (U32)strlen(d);}
static char* add(char* p,const char* s){while(*s)*p++=*s++;return p;}
static const struct {const char* id;const char* suffixes;} eligible[]={
  {"CHAR_Baraka","B"},
  {"CHAR_CyberZero","C"},
  {"CHAR_Cyrax","BC"},
  {"CHAR_Ermac","BC"},
  {"CHAR_FreddyKrueger",""},
  {"CHAR_Jade","BCD"},
  {"CHAR_Jax","B"},
  {"CHAR_JohnnyCage","B"},
  {"CHAR_Kabal","B"},
  {"CHAR_Kano","B"},
  {"CHAR_Kenshi",""},
  {"CHAR_Kitana","BCD"},
  {"CHAR_Kratos","B"},
  {"CHAR_KungLao","B"},
  {"CHAR_LiuKang","B"},
  {"CHAR_Mileena","BDE"},
  {"CHAR_Nightwolf","B"},
  {"CHAR_Noob","BD"},
  {"CHAR_QuanChi","B"},
  {"CHAR_Raiden","B"},
  {"CHAR_Rain",""},
  {"CHAR_Reptile","BC"},
  {"CHAR_Scorpion","BC"},
  {"CHAR_Sektor","BC"},
  {"CHAR_Sheeva","B"},
  {"CHAR_Sindel","B"},
  {"CHAR_Skarlet",""},
  {"CHAR_Smoke","BD"},
  {"CHAR_Sonya","B"},
  {"CHAR_Stryker","B"},
  {"CHAR_SubZero","BCF"}
};
static U32 rng;
static U32 random32(void){if(!rng){rng=GetTickCount()^0x9e3779b9UL;if(!rng)rng=1;}rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static U32 pick(U32 n){U32 r,limit=0xffffffffUL-(0xffffffffUL%n);do{r=random32();}while(r>limit);return (r-1)%n;}
static int exists(const char* id,char suffix){char file[128];char* p=add(file,"Asset\\");p=add(p,id);*p++='_';*p++=suffix;p=add(p,".xxx");*p=0;U32 attr=GetFileAttributesA(file);return attr!=0xffffffffUL && !(attr&0x10);}
/* Pool contains original (A) exactly once, followed by existing allowed suffixes. */
static U32 build_pool(const char* id,const char* variants,char* pool){U32 n=1,seen=0;pool[0]='A';for(;*variants;variants++){char c=*variants;if(c>='a'&&c<='z')c-=32;if(c<'B'||c>'Z')continue;U32 bit=1UL<<(c-'B');if(seen&bit)continue;seen|=bit;if(exists(id,c))pool[n++]=c;}pool[n]=0;return n;}

static int base_exists(const char* id){char file[128];char* p=add(file,"Asset\\");p=add(p,id);p=add(p,".xxx");*p=0;U32 attr=GetFileAttributesA(file);return attr!=0xffffffffUL&&!(attr&0x10);}
static int build_next_block(const U8* snapshot,U8 next[6][64]){
 U32 pool[sizeof(eligible)/sizeof(eligible[0])],n=0;
 const U8* previous=snapshot+0x110+6*0xc0;
 for(U32 i=0;i<sizeof(eligible)/sizeof(eligible[0]);i++){
  U8 id[64]={0};add((char*)id,eligible[i].id);
  if(!same_fighter(id,previous)&&base_exists(eligible[i].id))pool[n++]=i;
 }
 if(n<6)return 0;
 for(U32 k=0;k<6;k++){
  U32 j=pick(n),i=pool[j];pool[j]=pool[--n];
  char allowed[128],variants[27];
  GetPrivateProfileStringA("Costumes",eligible[i].id,eligible[i].suffixes,allowed,sizeof(allowed),".\\MK9LadderCostumes.ini");allowed[127]=0;
  U32 count=build_pool(eligible[i].id,allowed,variants);char suffix=variants[pick(count)];
  for(U32 x=0;x<64;x++)next[k][x]=0;
  char* p=add((char*)next[k],eligible[i].id);if(suffix!='A'){*p++='_';*p++=suffix;}*p=0;
 }
 return 1;
}

int main(void){U8 snapshot[0x850]={0},next[6][64];strcpy((char*)snapshot+0x110+6*0xc0,"CHAR_Scorpion_C");unsigned seen=0;
 for(unsigned t=0;t<10000;t++){assert(build_next_block(snapshot,next));for(unsigned i=0;i<6;i++){assert(!same_fighter(next[i],snapshot+0x110+6*0xc0));size_t len=strlen((char*)next[i]);assert(len<2||next[i][len-2]!='_'||next[i][len-1]!='B');for(unsigned j=0;j<i;j++)assert(!same_fighter(next[i],next[j]));assert(strlen((char*)next[i])<64);seen++;}}
 missing_all=1;assert(!build_next_block(snapshot,next));printf("%u generated entries checked; missing pool rejected\n",seen);}
