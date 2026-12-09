/* Native UI only: shadow GameInfo ladder substructure; never changes real index. */
#include "visual_plan.h"
#ifndef FLOOR_NUMBER
#define FLOOR_NUMBER(n) (n)
#endif
#define LADDER_ADDR 0x00e8d044UL
#define ROW_OFFSET 0xd0UL
#define ROW_BYTES 0xc0UL
#define TIME_OFFSET 0xe98UL
static U32 visual_refusal=0xffffffffUL,visual_num_logged=0xffffffffUL,visual_time_logged=0xffffffffUL;
static U32 visual_serial=0xffffffffUL,visual_built=0xffffffffUL,visual_fault,visual_pos_status,visual_num_status;
static U32 visual_prev_tag[VIEW_HISTORY],visual_prev_time[VIEW_HISTORY];
static U8 visual_prev[VIEW_HISTORY][ROW_BYTES];
static U8 visual_shadow[0xee0];
static U32 visual_intro_rows; /* only while stock initial UI fill is extended */
static U32 visual_plan_serial=0xffffffffUL,visual_plan_boundary=0xffffffffUL;
static U8 visual_plan_source[4][128],visual_next[6][64],visual_stages[6][64];
static U32 visual_kinds[6],visual_randomized;
static U32 visual_time_vm,visual_time_serial,visual_time_wins;
static void copy_n(U8* dst,const U8* src,U32 n){for(U32 i=0;i<n;i++)dst[i]=src[i];}
static void zero_n(U8* dst,U32 n){for(U32 i=0;i<n;i++)dst[i]=0;}
static void set32(U8* dst,U32 v){for(int i=0;i<4;i++)dst[i]=(U8)(v>>(i*8));}
static void visual_reset(void){
 if(visual_serial==mode_serial)return;
 visual_serial=mode_serial;visual_built=0xffffffffUL;visual_refusal=0xffffffffUL;visual_num_logged=visual_time_logged=0xffffffffUL;visual_fault=0;visual_time_vm=0;visual_plan_serial=0xffffffffUL;visual_intro_rows=0;
 for(U32 i=0;i<VIEW_HISTORY;i++)visual_prev_tag[i]=0xffffffffUL;
}
static int visual_enabled(void){return visual_pos_status==5&&visual_num_status==5&&native_advance_status==5&&pending_mode==2;}
static void visual_capture(const U8* snap,U32 pos,U32 wins){
 if(!visual_enabled())return;visual_reset();
 U32 i=wins%VIEW_HISTORY,t=0;readmem(LADDER_ADDR+TIME_OFFSET+4*pos,&t,4);
 copy_n(visual_prev[i],snap+ROW_OFFSET+ROW_BYTES*pos,ROW_BYTES);visual_prev_time[i]=t;visual_prev_tag[i]=wins;
 visual_built=0xffffffffUL;visual_time_vm=0;
}
static int visual_plan_matches(const U8* snap,U32 wins){
 if(visual_plan_serial!=mode_serial||visual_plan_boundary!=wins)return 0;
 for(U32 i=0;i<4;i++)if(!equal(visual_plan_source[i],snap+ROW_OFFSET+(6+i)*ROW_BYTES,128))return 0;
 return 1;
}
static int visual_prefetch(const U8* snap,U32 wins){
 if(visual_plan_matches(snap,wins))return 1;
 if(!build_next_block(snap,visual_next))return 0;
 if(!prepare_stages(snap))return 0;
 plan_boss_block(snap,visual_next,visual_stages,visual_kinds,wins);
 visual_randomized=randomize_ordinary_stages(snap,visual_stages,visual_kinds);
 for(U32 i=0;i<6;i++)if(!valid_char(visual_next[i])||!valid_stage(visual_stages[i]))return 0;
 for(U32 i=0;i<4;i++)copy_n(visual_plan_source[i],snap+ROW_OFFSET+(6+i)*ROW_BYTES,128);
 visual_plan_serial=mode_serial;visual_plan_boundary=wins;return 1;
}
static int visual_take_plan(const U8* snap,U32 wins,U8 next[6][64],U8 stages[6][64],U32 kinds[6],U32* randomized){
 if(!visual_enabled()||!visual_plan_matches(snap,wins)||!prepare_stages(snap))return 0;
 for(U32 i=0;i<6;i++){copy64(next[i],visual_next[i]);copy64(stages[i],visual_stages[i]);kinds[i]=visual_kinds[i];}
 *randomized=visual_randomized;visual_plan_serial=0xffffffffUL;msg("ENDLESS_UI_PREFETCH_USED\r\n");return 1;
}
static int visual_refuse(U32 code){
 if(visual_refusal!=code){visual_refusal=code;char b[100];char* q=add(b,"ENDLESS_UI_FALLBACK reason=");q=hex(q,code);q=add(q,"\r\n");line(b,(U32)(q-b));}return 0;
}
static int visual_build(void){
 if(!visual_enabled())return 0;visual_reset();
 U32 wins=cycle_serial==mode_serial?cycle_wins:0;
 if(visual_fault||wins>999999990UL||(cycle_serial==mode_serial&&cycle_fault))return visual_refuse(1);
 U8 snap[0x850];
 if(!readmem(LADDER_ADDR,snap,sizeof(snap))||word(snap+0xc)!=live_slot(wins))return visual_refuse(2);
 if(visual_built==wins)return 1;
 for(U32 i=0;i<10;i++)if(!valid_char(snap+ROW_OFFSET+i*ROW_BYTES+64)||!valid_stage(snap+ROW_OFFSET+i*ROW_BYTES))return visual_refuse(3);
 U32 first=view_start(wins),tail=boundary_wins(wins);
 if(first+VIEW_CELLS-1>tail&&!visual_prefetch(snap,tail))return visual_refuse(4);
 for(U32 i=0;i<VIEW_CELLS;i++){
  U32 j=0,kind=view_source(wins,first+i,&j);
  if(!kind||(kind==1&&visual_prev_tag[j]!=first+i))return visual_refuse(5);
 }
 zero_n(visual_shadow,sizeof(visual_shadow));copy_n(visual_shadow,snap,sizeof(snap));
 set32(visual_shadow+0xc,view_pos(wins));
 for(U32 i=0;i<VIEW_CELLS;i++){
  U32 j=0,kind=view_source(wins,first+i,&j),t=0;U8* dst=visual_shadow+ROW_OFFSET+i*ROW_BYTES;
  if(kind==1){copy_n(dst,visual_prev[j],ROW_BYTES);t=visual_prev_time[j];}
  else if(kind==2){copy_n(dst,snap+ROW_OFFSET+j*ROW_BYTES,ROW_BYTES);}
  else {zero_n(dst,ROW_BYTES);copy64(dst,visual_stages[j]);copy64(dst+64,visual_next[j]);}
  set32(visual_shadow+TIME_OFFSET+i*4,t);
 }
 visual_built=wins;visual_refusal=0xffffffffUL;
 char b[180];char* q=add(b,"ENDLESS_UI_WINDOW first=");q=hex(q,FLOOR_NUMBER(first+1));q=add(q," current=");q=hex(q,FLOOR_NUMBER(wins+1));q=add(q," last=");q=hex(q,FLOOR_NUMBER(first+VIEW_CELLS));q=add(q," visual_slot=");q=hex(q,view_pos(wins));q=add(q," real_slot=");q=hex(q,live_slot(wins));q=add(q,"\r\n");line(b,(U32)(q-b));
 return 1;
}
/* Floors 11–13 are the final three entries of the same first prefetch.
   Do not expand any live gameplay array. Extra rows only exist in the UI shadow. */
static int visual_extend_initial(void){
 if(!visual_build()||visual_built!=0||visual_plan_serial!=mode_serial||visual_plan_boundary!=6)return 0;
 for(U32 i=10;i<13;i++){U32 j=0;if(view_source(0,i,&j)!=3||j>=6||!valid_char(visual_next[j])||!valid_stage(visual_stages[j]))return 0;}
 for(U32 i=10;i<13;i++){U32 j=0;view_source(0,i,&j);U8* dst=visual_shadow+ROW_OFFSET+i*ROW_BYTES;zero_n(dst,ROW_BYTES);copy64(dst,visual_stages[j]);copy64(dst+64,visual_next[j]);set32(visual_shadow+TIME_OFFSET+4*i,0);}
 return 1;
}
#ifndef VISUAL_MODEL_ONLY
/* File offsets of only the GameInfo->ladder references in Ladder_SetupLadderScreen,
   plus the position used to build the stage%d animation in one_player_ladder. */
static const U32 vis_sites[][3]={
 {0x5b24,0x020c,0x22c},{0x5bbc,0x020d,0x22c},{0x5c88,0x020f,0x22c},
 {0x5de8,0x0217,0x22c},{0x5e80,0x0218,0x22c},{0x5f4c,0x021a,0x22c},
 {0x62e0,0x022f,0x22c},{0x644c,0x0231,0x22c},{0x6610,0x0236,0x22c},
 {0x6708,0x023a,0x22c},{0x6874,0x023c,0x22c},{0x6a88,0x0246,0x230},
 {0x6c40,0x0256,0x22c},{0x91b8,0x0340,0x3fc}
};
static int visual_code(U32 base,U32 off,U32 upper,U32 reg){
 U32 c[7],e[7]={0x458b00,0x10,(upper<<16)|4,reg,reg,0x34d4,1};
 return readmem(base+off,c,sizeof(c))&&equal((U8*)c,(U8*)e,sizeof(c));
}
static int visual_number_code(U32 base){U32 c[6],e[6]={0x458cb0,0x10,0x02080003,0x22c,0x160,1};return readmem(base+0x5a6c,c,sizeof(c))&&equal((U8*)c,(U8*)e,sizeof(c));}
static int visual_preflight(U32 base,U32 ctx){
 if(!ladder_preflight(base)||!gameinfo_import(ctx)||!visual_number_code(base))return 0;
 for(U32 i=0;i<sizeof(vis_sites)/sizeof(vis_sites[0]);i++)if(!visual_code(base,vis_sites[i][0],vis_sites[i][1],vis_sites[i][2]))return 0;
 return 1;
}
/* Arms only for the precise GetLadderTierCompletionTime call in the screen.
   Never redirect normal gameplay reads of the time statistics. */
static void visual_arm_time(U32 vm,U32 ip,U32 ctx,U32 g){
 if(!visual_enabled()||g<0x11e4)return;
 U32 base=g-0x11e4,c[5];
 if(ip==base+0x6b94&&ladder_preflight(base)){ /* 0x5168+0x1a24+8 */
  visual_time_vm=0;return;
 }
 if(ip!=base+0x6af0||!visual_preflight(base,ctx)||!visual_build())return; /* 0x50c4+0x1a24+8 */
 const U32 e[5]={0x459910,0,0x02490002,0x22c,0x204};
 if(readmem(ip-8,c,sizeof(c))&&equal((U8*)c,(U8*)e,sizeof(c))){visual_time_vm=vm;visual_time_serial=mode_serial;visual_time_wins=visual_built;}
}
static __declspec(noinline) int visual_dispatch(U32 kind){
 U32 vm=0,ctx=0,g=0,ip=0,locals=0,v=0,fl=0;
 if(!visual_enabled()||!readmem(0x00e39df4,&vm,4)||!vm||!readmem(vm+0x3c,&ip,4)||!readmem(vm+0x10,&locals,4)||!locals||!readmem(0x00e39df8,&ctx,4)||!ctx||!readmem(ctx+0x84,&g,4)||g<0x3000||g>0x7ff00000||!readmem(0x00e39df0,&fl,4)||fl!=0x10)return 0;
 if(kind==7&&ip==g+0x83dc&&visual_time_vm==vm&&visual_time_serial==mode_serial&&visual_time_wins==visual_built){
  /* fg_utils.mko global = code base 0x2814 - strings 0x6fc. */
  static const U32 h0[16]={1,0x638a9464,0x58,0xe,7,6,0,0,0xd0,2,0xd4d8,0xc20,0x6fc,0x59,0xd0,0};
  U32 h[16],base=g-0x2118;
  if(ip==base+0xa4f4&&readmem(base,h,64)&&equal((U8*)h,(const U8*)h0,64)&&gameinfo_import(ctx)&&visual_code(base,0xa4ec,0x04b8,4)&&readmem(locals+4,&v,4)&&v==GAMEINFO_ADDR){int ok=putword(locals+4,(U32)visual_shadow);if(ok&&visual_time_logged!=visual_built){visual_time_logged=visual_built;msg("ENDLESS_UI_TIME_MAPPED\r\n");}return ok;}
  return 0;
 }
 U32 base=g-0x11e4;
 if(kind==9){
  if(ip!=base+0x5a74)return 0;
  if(!visual_preflight(base,ctx)||!readmem(locals+0x160,&v,4)||v>=(visual_intro_rows==13?13:VIEW_CELLS))return visual_refuse(6);
  if(!visual_build())return 0;
  U32 n=FLOOR_NUMBER(view_start(visual_built)+v+1);
  int ok=putword(locals+0x22c,n);if(ok&&visual_num_logged!=visual_built){visual_num_logged=visual_built;msg("ENDLESS_UI_NUMBERS_APPLIED\r\n");}return ok;
 }
 /* GetBackgroundImageName is called only by Arena_Cog's nextArena and
    lastArena UI branches, which already pass a shadow index. The gameplay
    get_current_ladder_bgnd helper at 0x4194 is deliberately untouched. */
 if(kind==7&&ip==base+0x96dc){
  U32 index=~0U,tail[14];
  static const U32 expected[14]={0x458b00,0x10,0x03680004,0x10,0x10,0xd0,1,
                                0x458b00,0,0x03680004,0x10,0x10,8,0xc0};
  if(!visual_preflight(base,ctx)||!visual_code(base,0x96d4,0x0368,0x10)||
     !readmem(base+0x96f0,tail,sizeof(tail))||!equal((U8*)tail,(const U8*)expected,sizeof(tail))||
     !readmem(locals+0x10,&v,4)||v!=GAMEINFO_ADDR||!readmem(locals+8,&index,4)||
     !visual_build()||!visual_arena_row(visual_built,index))return visual_refuse(9);
  return putword(locals+0x10,(U32)visual_shadow);
 }
 for(U32 i=0;i<sizeof(vis_sites)/sizeof(vis_sites[0]);i++)if(ip==base+vis_sites[i][0]+8){
  U32 reg=vis_sites[i][2];
  if(!visual_preflight(base,ctx)||!readmem(locals+reg,&v,4)||v!=GAMEINFO_ADDR)return visual_refuse(7);
  if(!visual_build())return 0;
  U32 wrote=0;int result=WriteProcessMemory(GetCurrentProcess(),(void*)(locals+reg),&(U32){(U32)visual_shadow},4,&wrote);
  if(result&&wrote==4)return 1;
  if(wrote==4)return 1;return visual_refuse(8);
 }
 return 0;
}
static U32 visual_pos_resume=0x458b07,visual_num_resume=0x458cb5;
static __declspec(naked) void visual_pos_hook(void){
 __asm {
  pushfd
  push eax
  push ecx
  cmp dword ptr [pending_mode],2
  jne vp_bypass
  mov eax,dword ptr [0x00e39df4]
  test eax,eax
  jz vp_bypass
  mov eax,[eax+0x3c]
  mov ecx,dword ptr [0x00e39df8]
  test ecx,ecx
  jz vp_bypass
  sub eax,[ecx+0x84]
  cmp eax,0x83dc
  je vp_slow
  cmp eax,0x84f8
  je vp_slow
  cmp eax,0x4948
  jb vp_bypass
  cmp eax,0x5a64
  jbe vp_slow
  cmp eax,0x7fdc
  jne vp_bypass
 vp_slow:
  pop ecx
  pop eax
  popfd
  pushfd
  pushad
  mov ebx,esp
  sub esp,528
  and esp,-16
  fxsave [esp]
  cld
  push 7
  call visual_dispatch
  add esp,4
  test eax,eax
  jnz vp_skip
  fxrstor [esp]
  mov esp,ebx
  popad
  popfd
  jmp vp_resume
 vp_skip:
  fxrstor [esp]
  mov esp,ebx
  popad
  popfd
  ret
 vp_bypass:
  pop ecx
  pop eax
  popfd
 vp_resume:
  push ebx
  mov ebx,dword ptr [0x00e39df4]
  jmp dword ptr [visual_pos_resume]
 }
}
static __declspec(naked) void visual_num_hook(void){
 __asm {
  pushfd
  push eax
  push ecx
  cmp dword ptr [pending_mode],2
  jne vn_bypass
  mov eax,dword ptr [0x00e39df4]
  test eax,eax
  jz vn_bypass
  mov eax,[eax+0x3c]
  mov ecx,dword ptr [0x00e39df8]
  test ecx,ecx
  jz vn_bypass
  sub eax,[ecx+0x84]
  cmp eax,0x4890
  jne vn_bypass
  pop ecx
  pop eax
  popfd
  pushfd
  pushad
  mov ebx,esp
  sub esp,528
  and esp,-16
  fxsave [esp]
  cld
  push 9
  call visual_dispatch
  add esp,4
  test eax,eax
  jnz vn_skip
  fxrstor [esp]
  mov esp,ebx
  popad
  popfd
  jmp vn_resume
 vn_skip:
  fxrstor [esp]
  mov esp,ebx
  popad
  popfd
  ret
 vn_bypass:
  pop ecx
  pop eax
  popfd
 vn_resume:
  push esi
  push 2
  push 0x20
  jmp dword ptr [visual_num_resume]
 }
}

#endif /* VISUAL_MODEL_ONLY */
