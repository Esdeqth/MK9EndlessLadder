#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t U32;typedef uint8_t U8;
static U32 pending_mode=2,mode_serial=1,native_advance_status=5,cycle_serial=1,cycle_wins,cycle_fault;
static U8 game[0xec0];
static U32 seed,generated,used;
static void msg(const char*s){(void)s;}static void line(const char*b,U32 n){(void)b;(void)n;}
static char* add(char*p,const char*s){while(*s)*p++=*s++;return p;}
static char* hex(char*p,U32 n){return p+sprintf(p,"%08x",n);}
static int readmem(U32 a,void*out,U32 n){if(a<0xe8d044||a-0xe8d044>sizeof(game)||n>sizeof(game)-(a-0xe8d044))return 0;memcpy(out,game+a-0xe8d044,n);return 1;}
static U32 word(const U8*p){U32 v;memcpy(&v,p,4);return v;}
static int equal(const U8*a,const U8*b,U32 n){return !memcmp(a,b,n);}
static void copy64(U8*d,const U8*s){memcpy(d,s,64);}
static int valid_char(const U8*p){return !memcmp(p,"CHAR_",5)&&memchr(p,0,64)!=0;}
static int valid_stage(const U8*p){return !memcmp(p,"BGND_",5)&&memchr(p,0,64)!=0;}
static int build_next_block(const U8*s,U8 n[6][64]){(void)s;generated++;for(int i=0;i<6;i++){memset(n[i],0,64);sprintf((char*)n[i],"CHAR_F%u",++seed);}return 1;}
static int prepare_stages(const U8*s){(void)s;return 1;}
static void plan_boss_block(const U8*s,U8 n[6][64],U8 st[6][64],U32 k[6],U32 wins){(void)s;for(int i=0;i<6;i++){U32 f=wins+2+i;k[i]=f%10==0;if(k[i])sprintf((char*)n[i],"CHAR_BOSS_%u",f%30);memset(st[i],0,64);sprintf((char*)st[i],"BGND_%u",f);}}
static U32 randomize_ordinary_stages(const U8*s,U8 st[6][64],const U32 k[6]){(void)s;(void)st;(void)k;return 6;}
#define VISUAL_MODEL_ONLY
#include "visual_runtime.h"
#define N 10000
static U8 expected[N+20][128];static U32 known[N+20];
static void init(void){memset(game,0,sizeof(game));for(U32 i=0;i<10;i++){sprintf((char*)game+ROW_OFFSET+i*ROW_BYTES,"BGND_%u",i);sprintf((char*)game+ROW_OFFSET+i*ROW_BYTES+64,"CHAR_INIT_%u",i);}visual_pos_status=visual_num_status=5;}
int main(void){
 init();
 for(U32 wins=0;wins<N;wins++){
  cycle_wins=wins;U32 pos=live_slot(wins);set32(game+12,pos);
  assert(visual_build());if(wins==0){assert(visual_extend_initial());for(U32 i=10;i<13;i++){U8* p=visual_shadow+ROW_OFFSET+i*ROW_BYTES;assert(!memcmp(p,visual_stages[i-7],64));assert(!memcmp(p+64,visual_next[i-7],64));assert(word(visual_shadow+TIME_OFFSET+i*4)==0);memcpy(expected[i],p,128);known[i]=1;}}assert(word(visual_shadow+12)==view_pos(wins));assert(view_pos(wins)<=3);
  for(U32 i=0;i<10;i++){
   U32 f=view_start(wins)+i;U8* p=visual_shadow+ROW_OFFSET+i*ROW_BYTES;
   if(known[f])assert(!memcmp(expected[f],p,128));else {memcpy(expected[f],p,128);known[f]=1;}
   if(f<wins)assert(word(visual_shadow+TIME_OFFSET+i*4)==f+100);
   else if(f>=7&&((f+1)%10==0))assert(!memcmp(p+64,"CHAR_BOSS_",10));
  }
  assert(!memcmp(expected[wins],game+ROW_OFFSET+pos*ROW_BYTES,128));
  /* Arena cog uses visual row, not physical slot. Verify both images. */
  for(U32 i=0;i<13;i++)assert(visual_arena_row(wins,i)==(i==view_pos(wins)||(wins>0&&i==view_pos(wins)-1)));
  assert(!memcmp(visual_shadow+ROW_OFFSET+view_pos(wins)*ROW_BYTES,game+ROW_OFFSET+pos*ROW_BYTES,64));
  if(wins)assert(!memcmp(visual_shadow+ROW_OFFSET+(view_pos(wins)-1)*ROW_BYTES,expected[wins-1],64));
  set32(game+TIME_OFFSET+4*pos,wins+100);visual_capture(game,pos,wins);
  if(pos==6){U8 n[6][64],st[6][64];U32 k[6],r;assert(visual_take_plan(game,wins,n,st,k,&r));used++;
   for(int i=0;i<6;i++){memcpy(game+ROW_OFFSET+(i+1)*ROW_BYTES,st[i],64);memcpy(game+ROW_OFFSET+(i+1)*ROW_BYTES+64,n[i],64);}
  }
 }
 assert(generated==used||generated==used+1);
 pending_mode=1;assert(!visual_build());pending_mode=2;mode_serial++;cycle_serial=mode_serial;cycle_wins=0;init();assert(visual_build());assert(view_start(visual_built)==0);for(U32 i=0;i<VIEW_HISTORY;i++)assert(visual_prev_tag[i]==0xffffffffU);
 set32(game+12,1);assert(!visual_build());
 printf("%d rolling windows, %u consumed preview blocks, %u generated including reset; exact future/history/arena/time consistency; mode and position guards verified\n",N,used,generated);
}
