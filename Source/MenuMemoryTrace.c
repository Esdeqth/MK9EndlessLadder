/* MK9 Endless Ladder 1.0.1: automatic menu, cycle, difficulty and popup suppression, Windows x86.
   Offline; ordinary slots 1..6 recycled in blocks. */
typedef unsigned long U32; typedef unsigned char U8; typedef void* HANDLE;
#define API(ret,name,args) __declspec(dllimport) ret __stdcall name args __asm__("_" #name)
API(void*,GetModuleHandleA,(const char*));
API(void*,GetProcAddress,(void*,const char*));
API(U32,GetCurrentProcessId,(void));
API(HANDLE,GetCurrentProcess,(void));
API(int,ReadProcessMemory,(HANDLE,const void*,void*,U32,U32*));
API(int,WriteProcessMemory,(HANDLE,void*,const void*,U32,U32*));
API(int,CloseHandle,(HANDLE));
API(HANDLE,CreateThread,(void*,U32,U32(__stdcall*)(void*),void*,U32,U32*));
API(U32,GetTickCount,(void));
API(U32,GetFileAttributesA,(const char*));
API(int,MoveFileA,(const char*,const char*));
API(U32,GetModuleFileNameA,(HANDLE,char*,U32));
API(int,WritePrivateProfileStringA,(const char*,const char*,const char*,const char*));
API(U32,GetPrivateProfileStringA,(const char*,const char*,const char*,char*,U32,const char*));
API(int,GetModuleHandleExA,(U32,const char*,void**));
API(U32,VirtualQuery,(const void*,void*,U32));
API(void*,VirtualAlloc,(void*,U32,U32,U32));
API(int,VirtualProtect,(void*,U32,U32,U32*));
API(int,FlushInstructionCache,(HANDLE,const void*,U32));
typedef struct {U32 base,allocation,allocProtect,size,state,protect,type;} MBI;
static U8 buf[65536+120];
static char* add(char* p,const char* s){while(*s)*p++=*s++;return p;}
static char* hex(char* p,U32 n){static const char d[]="0123456789ABCDEF";p=add(p,"0x");for(int i=28;i>=0;i-=4)*p++=d[(n>>i)&15];return p;}
/* Release build: no diagnostic output or log file creation. */
#define line(b,len) ((void)0)
#define msg(s) ((void)0)
static int readmem(U32 a,void* out,U32 n){U32 r=0;return a>=0x10000&&ReadProcessMemory(GetCurrentProcess(),(void*)a,out,n,&r)&&r==n;}
static U32 word(const U8* p){return (U32)p[0]|((U32)p[1]<<8)|((U32)p[2]<<16)|((U32)p[3]<<24);}
static int equal(const U8* a,const U8* b,U32 n){for(U32 i=0;i<n;i++)if(a[i]!=b[i])return 0;return 1;}
static const U32 ids[6]={72,73,86,81,82,83};
static const U32 offsets[12]={9096,9104,9116,9128,9144,9156,9172,9188,9208,9224,9244,9260};
static const char* labels[12]={"Ladder","LadderDesc","TagLadder","TagLadderDesc","SlotMachine","SlotMachineDesc","TestYourMight","TestYourMightDesc","TestYourSight","TestYourSightDesc","TestYourStrike","TestYourStrikeDesc"};
static int str_at(U32 a,const char* s){U8 b[32];U32 n=0;while(s[n])n++;return readmem(a,b,n+1)&&equal(b,(const U8*)s,n+1);}
static int tablekind(const U8* p){
 if(word(p+8)!=72||word(p+28)!=73)return 0;
 int raw=1;for(int i=0;i<6;i++){if(word(p+20*i+8)!=ids[i]||word(p+20*i+12)||word(p+20*i+16))return 0;for(int j=0;j<2;j++)if(word(p+20*i+4*j)!=offsets[i*2+j])raw=0;}
 if(raw)return 1;
 for(int i=0;i<6;i++)for(int j=0;j<2;j++)if(!str_at(word(p+20*i+4*j),labels[i*2+j]))return 0;
 return 2;
}
#include "signatures.h"
static U32 target, target_alloc, target_owner, new_table, new_owner; static int changed;
static const char endless_key[]="EndlessLadder";
static const char endless_desc[]="EndlessLadderDesc";
static const U32 patch_off[4]={0xe798,0xe7d4,0xe7e8,0xe7ec};
static U32 old_values[4],new_values[4];
static U32 original_dispatch, original_ladder;
static int hooks_installed;
static volatile U32 menu_fault;
static U32 original_menu_open=0x45c280;
static U32 native_resume=0x45c285;
static volatile U32 native_menu_status;
static void menu_open_hook(void);
static volatile U32 pending_mode, active_mode, mode_serial;
static U32 ladder_base, ladder_candidates, orig_init, orig_advance;
static int ladder_hooks;
static U32 auto_serial, auto_attempts, auto_last, auto_armed;
#define AUTO_MAX_ATTEMPTS 12
static U32 cycle_serial, cycle_started, cycle_expected, cycle_fault, cycle_wins, cycle_rounds;
static U32 native_advance_status, advance_resume=0x459916;
#include "test_floor_model.h"
#define FLOOR_NUMBER(n) test_floor(n)
static int valid_char(const U8* p);
#include "cycle_gate.h"
#include "difficulty_gate.h"
#include "popup_gate.h"
static U32 difficulty_serial,difficulty_owned,difficulty_previous,difficulty_last,difficulty_ai_logged=0xffffffffUL;
#include "swap_gate.h"
#include "boss_gate.h"
static U8 ordinary_stages[6][64];
static U32 boss_stage_ready;
#define AUTO_INTERVAL_MS 3500

static const char* mode_name(U32 mode){return mode==2?"ENDLESS_LADDER":mode==1?"LADDER":"UNKNOWN";}

#include "storage_gate.h"
/* A script may be embedded inside an engine heap allocation. Require all
   touched ranges to be committed RW, in the SAME allocation as its header. */
static int menu_range(U32 addr,U32 size,U32 owner){
 MBI m;return VirtualQuery((void*)addr,&m,sizeof(m))==sizeof(m)&&storage_range(addr,size,owner,m.base,m.size,m.allocation,m.state,m.protect);
}
static U32 menu_storage(U32 base){
 MBI m;
 if(base<0x10000||base>0x7ffc0000||VirtualQuery((void*)base,&m,sizeof(m))!=sizeof(m)||!m.allocation)return 0;
 U32 owner=m.allocation;
 if(!menu_range(base,64,owner)||!menu_range(base+0xa590,120,owner)||!menu_range(base+0xe788,116,owner)||!menu_range(base+0x160dc,28,owner)||!menu_range(base+0x12e54,28,owner)||!menu_range(base+0x1a220,16,owner))return 0;
 return owner;
}
static int writable_target_at(U32 base){U8 h[64];return menu_storage(base)&&readmem(base,h,64)&&equal(h,header_sig,64);}
static int putword(U32 addr,U32 v){U32 n=0,after=0;return WriteProcessMemory(GetCurrentProcess(),(void*)addr,&v,4,&n)&&n==4&&readmem(addr,&after,4)&&after==v;}
/* Verified GameInfo field, used by PlayerSelect and native AI. No save-file writes. */
static int read_difficulty(U32* v){MBI m;return VirtualQuery((void*)DIFFICULTY_ADDR,&m,sizeof(m))==sizeof(m)&&m.allocation==0x400000&&m.state==0x1000&&(m.protect==4||m.protect==8)&&readmem(DIFFICULTY_ADDR,v,4)&&*v<=4;}
static int gameinfo_import(U32 ctx){U32 ext=0,obj=0;return readmem(ctx+0xa0,&ext,4)&&ext&&readmem(ext+8,&obj,4)&&obj==GAMEINFO_ADDR;}
static void difficulty_report(const char* tag,U32 wins,U32 level){char b[160];char* q=add(b,tag);q=add(q," wins=");q=hex(q,wins);q=add(q," level=");q=hex(q,level);q=add(q,"\r\n");line(b,(U32)(q-b));}
static void difficulty_release(void){
 if(!difficulty_owned)return;
 U32 now=0;
 if(read_difficulty(&now)&&now==difficulty_last&&putword(DIFFICULTY_ADDR,difficulty_previous))difficulty_report("ENDLESS_DIFFICULTY_RESTORED",cycle_wins,difficulty_previous);
 else msg("ENDLESS_DIFFICULTY_RELEASED: current state changed or restore not verified.\r\n");
 difficulty_owned=0;difficulty_ai_logged=0xffffffffUL;
}
static void difficulty_advance(U32 wins){
 if(!difficulty_owned||difficulty_serial!=mode_serial||pending_mode!=2)return;
 U32 desired=endless_level(wins),now=0;
 if(!read_difficulty(&now)){msg("ENDLESS_DIFFICULTY_REFUSED: invalid field.\r\n");return;}
 if(now==desired&&difficulty_last==desired)return;
 if(now!=desired&&!putword(DIFFICULTY_ADDR,desired)){msg("ENDLESS_DIFFICULTY_WRITE_FAILED.\r\n");return;}
 difficulty_last=desired;difficulty_report("ENDLESS_DIFFICULTY_ADVANCED",wins,desired);
}
/* The initial PlayerSelect branch calls ShowLadderDifficultyPopup and
   plays BuildOnToDisable even when CheckForStart later bypasses the popup.
   VM dispatcher 0x45c9d3..0x45ca08 advances VM+8 before calling opcode.
   Reuse the original conditional branch's destination (stats predicate).
   This skips only the difficulty presentation block, no persistent edits. */
static int try_hide_difficulty_popup(U32 vm,U32 ip,U32 ctx,U32 g){
 U32 variant=ip==g+0xab68?1:ip==g+0xacd0?2:0;
 if(!variant||pending_mode!=2||native_advance_status!=5)return 0;
 U32 base=g-(variant==1?0x76c8:0x76fa),calloff=variant==1?0x2bacc:0x2bc66;
 U32 site=ip-8,h[16],c[20],first[8],branch[4],end[4],dest[8],next=0,level=0;
 MBI m;
 if(VirtualQuery((void*)base,&m,sizeof(m))!=sizeof(m)||!m.allocation||
    !menu_range(base,64,m.allocation)||!menu_range(base+calloff,sizeof(c),m.allocation)||
    !menu_range(site,sizeof(first),m.allocation)||!menu_range(site+0x100,sizeof(branch),m.allocation)||
    !menu_range(site+0x1d0,sizeof(end),m.allocation)||!menu_range(site+0x1e0,sizeof(dest),m.allocation)||
    !readmem(base,h,sizeof(h))||!readmem(base+calloff,c,sizeof(c))||
    !gameinfo_import(ctx)||!read_difficulty(&level)||difficulty_gate(pending_mode,GAMEINFO_ADDR,level,h,c)!=variant||
    !readmem(site,first,sizeof(first))||!readmem(site+0x100,branch,sizeof(branch))||
    !readmem(site+0x1d0,end,sizeof(end))||!readmem(site+0x1e0,dest,sizeof(dest))||!readmem(vm+8,&next,4)){
  msg("ENDLESS_DIFFICULTY_POPUP_REFUSED: preflight; original presentation retained.\r\n");return 0;
 }
 U32 target=popup_target(pending_mode,variant,g,ip,next,first,branch,end,dest);
 if(!target){msg("ENDLESS_DIFFICULTY_POPUP_REFUSED: instruction or VM next-IP mismatch.\r\n");return 0;}
 if(!putword(vm+8,target)){
  /* Do not suppress the original call unless the next instruction was changed.
     If the write happened despite a failed readback, verify before returning. */
  U32 check=0;if(!readmem(vm+8,&check,4)||check!=target){msg("ENDLESS_DIFFICULTY_POPUP_WRITE_FAILED.\r\n");return 0;}
 }
 msg("ENDLESS_DIFFICULTY_POPUP_SKIPPED: original stats branch preserved.\r\n");return 1;
}
/* The original caller reads VM+1c immediately, then negates it to decide
   whether to return. Bypass only this exact verified call in ENDLESS mode. */
static __declspec(noinline) int try_auto_difficulty(void){
 U32 vm=0,ip=0,ctx=0,g=0,level=0,h[16],c[20];
 if(pending_mode!=2||native_advance_status!=5||!readmem(0x00e39df4,&vm,4)||!vm||!readmem(vm+0x3c,&ip,4)||!readmem(0x00e39df8,&ctx,4)||!ctx||!readmem(ctx+0x84,&g,4)||g<0x176c8||g>0x7ff00000)return 0;
 if(ip==g+0xab68||ip==g+0xacd0)return try_hide_difficulty_popup(vm,ip,ctx,g);
 if(ip!=g+0x2440c&&ip!=g+0x24574)return 0;
 U32 variant=ip==g+0x2440c?1:2;
 U32 base=g-(variant==1?0x76c8:0x76fa),calloff=variant==1?0x2bacc:0x2bc66;
 MBI m;if(VirtualQuery((void*)base,&m,sizeof(m))!=sizeof(m)||!m.allocation||!menu_range(base,64,m.allocation)||!menu_range(base+calloff,sizeof(c),m.allocation)||!readmem(base,h,sizeof(h))||!readmem(base+calloff,c,sizeof(c))||!gameinfo_import(ctx)||!read_difficulty(&level)||difficulty_gate(pending_mode,GAMEINFO_ADDR,level,h,c)!=variant){msg("ENDLESS_DIFFICULTY_BYPASS_REFUSED: original popup retained.\r\n");return 0;}
 if(difficulty_owned&&difficulty_serial==mode_serial){return putword(vm+0x1c,1);}
 if(difficulty_owned)difficulty_release();
 if(!read_difficulty(&level))return 0;
 if(!putword(DIFFICULTY_ADDR,0)){msg("ENDLESS_DIFFICULTY_START_FAILED.\r\n");return 0;}
 if(!putword(vm+0x1c,1)){putword(DIFFICULTY_ADDR,level);msg("ENDLESS_DIFFICULTY_BYPASS_FAILED: original popup retained.\r\n");return 0;}
 difficulty_owned=1;difficulty_serial=mode_serial;difficulty_previous=level;difficulty_last=0;difficulty_ai_logged=0xffffffffUL;
 difficulty_report("ENDLESS_DIFFICULTY_AUTO_SELECTED",0,0);return 1;
}
/* E798 and E7D4 are original VM setup operands; E7D4 is a destination index.
   Only E7E8 (resolved call table) and E7EC (call count) may be written. */
#include "menu_gate.h"
static int codecheck_at(U32 base,int patched){
 U32 t=base+0xa590; U32 c[29]; if(!writable_target_at(base)||!readmem(base+0xe788,c,sizeof(c)))return 0;
 return menu_code_gate(c,t,patched,(U32)menu_open_hook,new_values);
}
static int codecheck(int patched){return target_alloc&&target==target_alloc+0xa590&&codecheck_at(target_alloc,patched);}
static U32 allocate_table(U32 global){
 if(new_table&&new_owner==target_alloc)return new_table;
 U32 a=(global+0xffff)&~0xffffUL; U32 limit=global+0x3fff0000UL;if(limit<global||limit>0x7fff0000UL)limit=0x7fff0000UL;
 MBI m;while(a<limit&&VirtualQuery((void*)a,&m,sizeof(m))==sizeof(m)){
  U32 end=m.base+m.size;if(end<=a)break;
  if(m.state==0x10000&&end-a>=4096){void* p=VirtualAlloc((void*)a,4096,0x3000,4);if((U32)p==a){new_table=a;new_owner=target_alloc;return a;}}
  if(end>0x7fff0000UL)break;a=(end+0xffff)&~0xffffUL;
 }return 0;
}
static void report_patch(const char* label){char b[256];char* q=add(b,label);q=add(q," table=");q=hex(q,new_table);q=add(q," call_count=7; original_setup_unchanged\r\n");line(b,(U32)(q-b));}
static int restore_words(void){int ok=1;for(int i=3;i>=2;i--)if(!putword(target_alloc+patch_off[i],old_values[i]))ok=0;return ok&&codecheck(0);}
/* Read the live menu globals at exact VM instructions, not on keyboard input.
   No game mode state or opponent data is changed. */
static void selection_report(const char* event,int vm){
 U32 global=target-0x3a4, ctx=0, ctxglobal=0, fields[4]={0}, row[5]={0};
 if(!target||!readmem(global+0x6d8,fields,sizeof(fields)))return;
 if(vm){readmem(0x00e39df8,&ctx,4);if(ctx)readmem(ctx+0x84,&ctxglobal,4);if(ctxglobal!=global)return;}
 U32 idx=fields[3],table=fields[0];
 const char* mode="UNKNOWN";
 if((!vm||ctxglobal==global)&&table==new_table&&idx<7&&readmem(table+20*idx,row,20)){
  if(idx==0&&row[2]==72&&str_at(row[0],"Ladder"))mode="LADDER";
  else if(idx==2&&row[2]==72&&str_at(row[0],"EndlessLadder"))mode="ENDLESS_LADDER";
  else mode="OTHER";
 }else if((!vm||ctxglobal==global)&&table==target&&idx<6&&readmem(table+20*idx,row,20)&&idx==0&&row[2]==72)mode="LADDER_ORIGINAL";
 if(vm&&event[0]=='L'){
  difficulty_release();
  if(ctxglobal==global&&table==new_table&&idx==2&&row[2]==72&&str_at(row[0],"EndlessLadder"))pending_mode=2;
  else if(ctxglobal==global&&idx==0&&row[2]==72&&(table==target||table==new_table))pending_mode=1;
  else pending_mode=0;
  mode_serial++;char m[128];char* end=add(m,"MODE_PENDING=");end=add(end,mode_name(pending_mode));end=add(end,"\r\n");line(m,(U32)(end-m));
 }
 char b[512];char* q=add(b,event);q=add(q," tick=");q=hex(q,GetTickCount());q=add(q," table=");q=hex(q,table);q=add(q," count_field=");q=hex(q,fields[2]);q=add(q," index=");q=hex(q,idx);q=add(q," handler=");q=hex(q,row[2]);q=add(q," vm_global=");q=hex(q,ctxglobal);q=add(q," expected_global=");q=hex(q,global);q=add(q," mode=");q=add(q,mode);q=add(q,"\r\n");line(b,(U32)(q-b));
}
static __declspec(noinline) void trace_dispatch(void){selection_report("DISPATCH",1);}
static __declspec(noinline) void trace_ladder(void){selection_report("LADDER_ENTRY",1);}
static __declspec(naked) void dispatch_hook(void){__asm {pushfd} __asm {pushad} __asm {mov ebx, esp} __asm {sub esp, 528} __asm {and esp, -16} __asm {fxsave [esp]} __asm {cld} __asm {call trace_dispatch} __asm {fxrstor [esp]} __asm {mov esp, ebx} __asm {popad} __asm {popfd} __asm {jmp dword ptr [original_dispatch]}}
static __declspec(naked) void ladder_hook(void){__asm {pushfd} __asm {pushad} __asm {mov ebx, esp} __asm {sub esp, 528} __asm {and esp, -16} __asm {fxsave [esp]} __asm {cld} __asm {call trace_ladder} __asm {fxrstor [esp]} __asm {mov esp, ebx} __asm {popad} __asm {popfd} __asm {jmp dword ptr [original_ladder]}}
static int executable_game(U32 p){MBI m;return p>=0x401000&&p<0x00ca0000&&VirtualQuery((void*)p,&m,sizeof(m))==sizeof(m)&&m.allocation==0x400000&&m.state==0x1000&&(m.protect==0x20||m.protect==0x40);}
static int ladder_preflight(U32 base){
 U8 h[64]; U32 a[5],b[5];
 const U32 ai[4]={0,0x03780002,0x1c,0x80000002}, bi[4]={0,0x014d0002,0xc,0x80000001};
 return readmem(base,h,64)&&equal(h,ladder_header,64)&&readmem(base+0x97b8,a,sizeof(a))&&readmem(base+0x4258,b,sizeof(b))&&a[0]==0x459910&&b[0]==0x459910&&executable_game(a[0])&&equal((U8*)(a+1),(U8*)ai,sizeof(ai))&&equal((U8*)(b+1),(U8*)bi,sizeof(bi));
}
static void ladder_event(const char* ev,U32 mode){
 U32 pos=0xffffffff,ctx=0,g=0;readmem(0x00e8d050,&pos,4);readmem(0x00e39df8,&ctx,4);if(ctx)readmem(ctx+0x84,&g,4);
 char b[256];char* q=add(b,ev);q=add(q," mode=");q=add(q,mode_name(mode));q=add(q," position_before=");q=hex(q,pos);q=add(q," vm_global=");q=hex(q,g);q=add(q," tick=");q=hex(q,GetTickCount());q=add(q,"\r\n");line(b,(U32)(q-b));
}
static __declspec(noinline) void trace_init(void){active_mode=pending_mode;pending_mode=0;ladder_event("LADDER_INIT",active_mode);}
static int putbytes(U32 addr,const U8* bytes,U32 n){U8 after[64];U32 written=0;return n<=64&&WriteProcessMemory(GetCurrentProcess(),(void*)addr,bytes,n,&written)&&written==n&&readmem(addr,after,n)&&equal(after,bytes,n);}
static int restore_field(U32 addr,const U8* before,const U8* replacement){U8 now[64];if(!readmem(addr,now,64))return 0;if(equal(now,before,64))return 1;if(!equal(now,replacement,64))return 0;return putbytes(addr,before,64);}
/* Known registered roster IDs and default variants from the previously tested costume plugin. */
#include "eligible_roster.h"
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
/* Keep original ordinary stage rotation, copy boss arena and name from
   stock templates 7..9, never enter final index 9 in Endless. */
#include "boss_plan.h"
#include "arena_plan.h"
#include "visual_runtime.h"
#include "intro_extension.h"
#include "record_runtime.h"
#include "stats_runtime.h"
static void boss_report(const char* tag,U32 fight,U32 slot,const U8* name,const U8* stage){
 char b[256];char* q=add(b,tag);q=add(q," fight=");q=hex(q,fight);q=add(q," slot=");q=hex(q,slot);q=add(q," name=");q=add(q,(const char*)name);q=add(q," stage=");q=add(q,(const char*)stage);q=add(q,"\r\n");line(b,(U32)(q-b));
}
static void cycle_report(const char* tag,U32 pos,U32 expected){char b[256];char* q=add(b,tag);q=add(q," wins=");q=hex(q,cycle_wins);q=add(q," position_before=");q=hex(q,pos);q=add(q," expected_next=");q=hex(q,expected);q=add(q," refills=");q=hex(q,cycle_rounds);q=add(q," next_floor=");q=hex(q,test_floor(cycle_wins+1));q=add(q,"\r\n");line(b,(U32)(q-b));}
static void cycle_step(void){
 U32 vm=0,ip=0,ctx=0,g=0,serial=mode_serial;
 if(native_advance_status!=5||pending_mode!=2||!readmem(0x00e39df4,&vm,4)||!vm||!readmem(vm+0x3c,&ip,4)||!readmem(0x00e39df8,&ctx,4)||!ctx||!readmem(ctx+0x84,&g,4)||g<0x111e4||g>0x7fff0000)return;
 U32 base=g-0x11e4;
 if(ip!=base+0x4260||!ladder_preflight(base))return;
 if(cycle_serial!=serial){cycle_serial=serial;cycle_started=cycle_expected=cycle_fault=cycle_wins=cycle_rounds=0;if(!test_active_offset())boss_stage_ready=0;}
 U8 snapshot[0x850];if(!readmem(0x00e8d044,snapshot,sizeof(snapshot)))return;
 U32 pos=word(snapshot+0xc),action=cycle_action(pending_mode,pos,cycle_started,cycle_expected,cycle_fault);
 if(!action){if(!cycle_fault){cycle_fault=1;cycle_report("ENDLESS_CYCLE_REFUSED: unexpected position; original advance",pos,cycle_expected);}return;}
 for(int i=0;i<10;i++)if(!valid_char(snapshot+0x110+i*0xc0)){cycle_fault=1;msg("ENDLESS_CYCLE_REFUSED: invalid roster; original advance.\r\n");return;}
 visual_capture(snapshot,pos,cycle_wins);
 if(action==1){cycle_started=1;cycle_wins++;record_update(cycle_wins);cycle_expected=cycle_next(pos);cycle_report("ENDLESS_ADVANCE",pos,cycle_expected);difficulty_advance(cycle_wins);
  U32 kind=boss_kind(test_floor(cycle_wins+1));const U8* name=snapshot+0x110+cycle_expected*0xc0;const U8* stage=snapshot+0xd0+cycle_expected*0xc0;
  if(kind&&boss_template_valid(kind,name,stage))boss_report("ENDLESS_BOSS_NEXT",test_floor(cycle_wins+1),cycle_expected,name,stage);return;}
 U8 next[6][64],stages[6][64],verify[64];U32 kinds[6];
 U32 randomized=0;
 if(!visual_take_plan(snapshot,cycle_wins,next,stages,kinds,&randomized)){
  if(!build_next_block(snapshot,next)){cycle_fault=1;msg("ENDLESS_REFILL_SKIPPED: fewer than six eligible installed fighters; original advance.\r\n");return;}
  prepare_stages(snapshot);plan_boss_block(snapshot,next,stages,kinds,cycle_wins);
  randomized=randomize_ordinary_stages(snapshot,stages,kinds);
 }
 if(!randomized)msg("ENDLESS_ARENA_FALLBACK: no eligible stock arena pool or invalid initial stages.\r\n");
 for(U32 i=0;i<10;i++){U32 off=0x110+i*0xc0,st=off-0x40;if(!readmem(0x00e8d044+off,verify,64)||!equal(verify,snapshot+off,64)||!readmem(0x00e8d044+st,verify,64)||!equal(verify,snapshot+st,64)){cycle_fault=1;msg("ENDLESS_REFILL_SKIPPED: roster or stage changed.\r\n");return;}}
 U32 check=0;if(mode_serial!=serial||pending_mode!=2||!readmem(0x00e8d050,&check,4)||check!=6){cycle_fault=1;msg("ENDLESS_REFILL_SKIPPED: state changed.\r\n");return;}
 U32 written=0,stages_written=0;int ok=1;
 for(U32 k=0;k<6;k++){written=k+1;if(!putbytes(0x00e8d044+0x110+(k+1)*0xc0,next[k],64)){ok=0;break;}}
 if(ok&&boss_stage_ready)for(U32 k=0;k<6;k++){stages_written=k+1;U32 off=0xd0+(k+1)*0xc0;if(!equal(stages[k],snapshot+off,64)&&!putbytes(0x00e8d044+off,stages[k],64)){ok=0;break;}}
 if(ok&&putword(0x00e8d050,0)){
  cycle_started=1;cycle_wins++;record_update(cycle_wins);cycle_rounds++;cycle_expected=1;
  cycle_report("ENDLESS_REFILL_APPLIED",pos,1);difficulty_advance(cycle_wins);
  for(U32 k=0;k<6;k++)if(!kinds[k]&&valid_stage(stages[k]))boss_report("ENDLESS_ARENA_SCHEDULED",test_floor(cycle_wins+1+k),k+1,next[k],stages[k]);
  for(U32 k=0;k<6;k++)if(kinds[k]){boss_report("ENDLESS_BOSS_SCHEDULED",test_floor(cycle_wins+1+k),k+1,next[k],stages[k]);if(!k)boss_report("ENDLESS_BOSS_NEXT",test_floor(cycle_wins+1),1,next[k],stages[k]);}
  for(U32 k=0;k<6;k++){char b[128];char* q=add(b," next_slot=");q=hex(q,k+1);q=add(q," name=");q=add(q,(char*)next[k]);q=add(q,"\r\n");line(b,(U32)(q-b));}return;
 }
 U32 current=0;int restored=readmem(0x00e8d050,&current,4)&&(current==6||(current==0&&putword(0x00e8d050,6)));
 for(U32 k=0;k<written;k++)if(!restore_field(0x00e8d044+0x110+(k+1)*0xc0,snapshot+0x110+(k+1)*0xc0,next[k]))restored=0;
 for(U32 k=0;k<stages_written;k++)if(!restore_field(0x00e8d044+0xd0+(k+1)*0xc0,snapshot+0xd0+(k+1)*0xc0,stages[k]))restored=0;
 cycle_fault=1;msg(restored?"ENDLESS_REFILL_FAILED: rollback verified.\r\n":"ENDLESS_REFILL_ROLLBACK_INCOMPLETE: CLOSE GAME.\r\n");
}
#include "loss_gate.h"
#include "results_call.h"
#include "results_probe.h"
static U32 loss_serial=0xffffffffUL,loss_exit_serial=0xffffffffUL,loss_refusal_serial=0xffffffffUL;
static void loss_report(const char* tag){
 U32 wins=cycle_serial==mode_serial?cycle_wins:0;
 char b[160];char* q=add(b,tag);q=add(q," wins=");q=hex(q,wins);q=add(q," defeated_on=");q=hex(q,test_floor(wins+1));q=add(q,"\r\n");line(b,(U32)(q-b));
}
/* Verified native table 3AEA: reset, setter and getter of a single DWORD.
   No new machine-code hook. Never touches the response in other modes. */
static int loss_response_preflight(U32* old){
 U32 a=GAMEINFO_ADDR+LOSS_RESPONSE_OFFSET,table[3];MBI m;
 const U32 expected[3]={0x8d3b60,0x8e3ce0,0x8e3cb0};
 const U8 reset[7]={0xc7,1,0xff,0xff,0xff,0xff,0xc3},setter[12]={0x55,0x8b,0xec,0x8b,0x45,8,0x89,1,0x5d,0xc2,4,0},getter[3]={0x8b,1,0xc3};
 U8 x[7],y[12],z[3];
 return readmem(0xdf3c6c,table,sizeof(table))&&loss_words(table,expected,3)&&readmem(0x80e7b0,x,sizeof(x))&&equal(x,reset,sizeof(x))&&readmem(0xb94ad0,y,sizeof(y))&&equal(y,setter,sizeof(y))&&readmem(0x80e7c0,z,sizeof(z))&&equal(z,getter,sizeof(z))&&VirtualQuery((void*)a,&m,sizeof(m))==sizeof(m)&&m.allocation==0x400000&&m.state==0x1000&&(m.protect==4||m.protect==8)&&readmem(a,old,4)&&(*old<=2||*old==0xffffffffUL);
}
static void loss_dispatch(U32 vm,U32 ip,U32 ctx,U32 g){
 if(pending_mode!=2||native_advance_status!=5||!gameinfo_import(ctx))return;
 U32 old=0,next=0,base,owner;MBI m;
 if(!readmem(vm+8,&next,4)||!loss_response_preflight(&old))return;
 if(ip==g+LOSS_ASK_DELTA){
  if(g<0x1158c||g>0x7ff00000)return;base=g-0x158c;
  U32 h[16],c[17],end,no[19],dest;
  if(VirtualQuery((void*)base,&m,sizeof(m))!=sizeof(m)||!(owner=m.allocation)||!menu_range(base,64,owner)||!menu_range(base+0x26b4,sizeof(c),owner)||!menu_range(base+0x28a8,4,owner)||!menu_range(base+0x28f8,sizeof(no),owner)||!readmem(base,h,sizeof(h))||!readmem(base+0x26b4,c,sizeof(c))||!readmem(base+0x28a8,&end,4)||!readmem(base+0x28f8,no,sizeof(no)))return;
  dest=loss_ask_gate(pending_mode,g,ip,next,h,c,end,no);if(!dest){if(h[0]==1&&h[1]==0x638a9464&&h[2]==0x31&&loss_refusal_serial!=mode_serial){loss_refusal_serial=mode_serial;msg("ENDLESS_CONTINUE_REFUSED: msg_boxes signature or next IP mismatch.\r\n");}return;}
  if(!putword(GAMEINFO_ADDR+LOSS_RESPONSE_OFFSET,0)){msg("ENDLESS_CONTINUE_REFUSED: response write not verified.\r\n");return;}
  if(!putword(vm+8,dest)){
   U32 now=0;if(!readmem(vm+8,&now,4)||now!=dest){putword(GAMEINFO_ADDR+LOSS_RESPONSE_OFFSET,old);msg("ENDLESS_CONTINUE_REFUSED: return target not verified.\r\n");return;}
  }
  if(loss_serial!=mode_serial){loss_serial=mode_serial;loss_report("ENDLESS_CONTINUE_SKIPPED");}return;
 }
 if(ip==g+LOSS_LADDER_DELTA){
  if(g<0x111e4||g>0x7ff00000)return;base=g-0x11e4;
  U32 c[33],d[3],a[6];
  if(!ladder_preflight(base)||VirtualQuery((void*)base,&m,sizeof(m))!=sizeof(m)||!(owner=m.allocation)||!menu_range(base+0x3d2c,sizeof(c),owner)||!menu_range(base+0x3e38,sizeof(d),owner)||!menu_range(base+0x3ea8,sizeof(a),owner)||!readmem(base+0x3d2c,c,sizeof(c))||!readmem(base+0x3e38,d,sizeof(d))||!readmem(base+0x3ea8,a,sizeof(a))||!loss_ladder_gate(pending_mode,g,ip,next,c,d,a))return;
  /* The zero-result switch case is the stock cleanup -> StartMainMenu.
     Accept known relative operands or exact relocated strings only. */
  if(!((a[4]==0x4dd&&a[5]==0x4ed)||(str_at(a[4],"MainMenu.mko")&&str_at(a[5],"StartMainMenu"))))return;
  if(!putword(GAMEINFO_ADDR+LOSS_RESPONSE_OFFSET,0)){msg("ENDLESS_LOSS_EXIT_REFUSED: response write not verified.\r\n");return;}
  if(loss_exit_serial!=mode_serial){loss_exit_serial=mode_serial;loss_report("ENDLESS_LOSS_EXIT: original main menu branch");if(loss_serial==mode_serial&&(cycle_serial!=mode_serial||!cycle_fault)){record_finish(cycle_serial==mode_serial?cycle_wins:0);result_probe(vm,ctx,g);}}
 }
}
#include "boss_loading_gate.h"
static void boss_loading_dispatch(U32 vm,U32 ip,U32 ctx,U32 g){
 U32 wins=cycle_serial==mode_serial?cycle_wins:0;
 U32 floor=test_floor(wins+1),kind=boss_kind(floor),pos=~0U,next=0,dest=0;
 U32 code[sizeof(boss_loading_words)/sizeof(boss_loading_words[0])];U8 row[192];
 if(kind!=2&&kind!=3)return;
 if(!difficulty_owned||difficulty_serial!=mode_serial||native_advance_status!=5||(cycle_serial==mode_serial&&cycle_fault)||g<0x111e4||g>0x7ff00000||!ladder_preflight(g-0x11e4)||!gameinfo_import(ctx))return;
 if(!readmem(0x00e8d050,&pos,4)||pos>=7||!readmem(0x00e8d044+0xd0+pos*0xc0,row,sizeof(row))||!boss_template_valid(kind,row+64,row)){msg("ENDLESS_BOSS_LOADING_REFUSED: roster not verified.\r\n");return;}
 if(!readmem(vm+8,&next,4)||!readmem(g+BOSS_LOADING_SIGNATURE,code,sizeof(code))||!(dest=boss_loading_gate(pending_mode,result_phase,kind,pos,live_slot(wins),g,ip,next,code))){msg("ENDLESS_BOSS_LOADING_REFUSED: stock branch or VM scope.\r\n");return;}
 if(!putword(vm+8,dest)){msg("ENDLESS_BOSS_LOADING_REFUSED: next instruction write.\r\n");return;}
 boss_report("ENDLESS_BOSS_LOADING_STOCK_BRANCH",floor,pos,row+64,row);
}
#include "secret_gate.h"
static void secret_dispatch(U32 vm,U32 ip,U32 ctx,U32 g){
 U32 prefix[sizeof(secret_prefix_words)/sizeof(U32)],tail[sizeof(secret_false_words)/sizeof(U32)],call[7],next=0,dest=0;
 if(pending_mode!=2||!difficulty_owned||difficulty_serial!=mode_serial||result_phase||g<0x111e4||g>0x7ff00000||!ladder_preflight(g-0x11e4)||!gameinfo_import(ctx))return;
 if(!readmem(vm+8,&next,4)||!readmem(g+SECRET_PREFIX,prefix,sizeof(prefix))||!readmem(g+SECRET_TARGET,tail,sizeof(tail)))return;
 /* The arena callback has a relocated function and string operand. */
 if(!readmem(g-0x11e4+0x3650,call,sizeof(call))||call[0]!=0x4596d0||call[1]!=0x14||call[2]!=0x00d60004||call[4]!=0x18||call[6]!=0xdeadbeef||!(call[5]==0x42d||str_at(call[5],"bgnd_insert_secret_fight")))return;
 dest=secret_skip_target(pending_mode,difficulty_owned,difficulty_serial==mode_serial,result_phase,g,ip,next,prefix,tail);
 if(dest)putword(vm+8,dest);
}
static __declspec(noinline) void trace_native_advance(void){
 U32 vm=0,ip=0,ctx=0,g=0;
 if(!readmem(0x00e39df4,&vm,4)||!vm||!readmem(vm+0x3c,&ip,4)||!readmem(0x00e39df8,&ctx,4)||!ctx||!readmem(ctx+0x84,&g,4))return;
 if(ip==g+EXT_PREP_DELTA){ext_prepare(vm,ip,ctx,g);return;}
 if(ip==g+EXT_DELTA){ext_intro(vm,ip,ctx,g);return;}
 if(pending_mode!=2)return;
 if(ip==g+SECRET_SITE){secret_dispatch(vm,ip,ctx,g);return;}
 if(ip==g+BOSS_LOADING_SITE){boss_loading_dispatch(vm,ip,ctx,g);return;}
 if(ip==g+RESULT_UI_DELTA){result_screen_ui(vm,ip,ctx,g);return;}
 if(ip==g+STATS_LABEL_DELTA||ip==g+PAUSE_STATS_LABEL_DELTA){stats_dispatch(vm,ip,ctx,g);return;}
 if(ip==g+LOSS_ASK_DELTA||ip==g+LOSS_LADDER_DELTA){loss_dispatch(vm,ip,ctx,g);return;}
 if(ip==g+0x307c){cycle_step();return;}
 if(ip==g+0x590c||ip==g+0x59b0){visual_arm_time(vm,ip,ctx,g);return;}
 if(pending_mode!=2)return;
 if((ip==g+0x6a2c||ip==g+0x63ac)&&g>=0x1a1ec){
  U32 base=g-0xa1ec,c[5];U8 h[64];
  const U32 start[5]={0x459910,0,0x046b0002,4,0x80000001};
  const U32 back[5]={0x459910,0,0x04280002,0,0x80000001};
  if(readmem(base,h,64)&&equal(h,header_sig,64)&&readmem(ip-8,c,sizeof(c))&&equal((U8*)c,(const U8*)(ip==g+0x6a2c?start:back),sizeof(c))){difficulty_release();pending_mode=active_mode=0;mode_serial++;msg("ENDLESS_SESSION_END: main menu.\r\n");}return;
 }

}
/* The opcode is shared by many scripts. Only this exact ladder IP takes the
   slow path; preserve all CPU state and replay the displaced 6-byte load. */
static __declspec(naked) void native_advance_hook(void){
 __asm {
  pushfd
  push eax
  push ecx
  cmp dword ptr [pending_mode],2
  je advance_mode_ok
  cmp dword ptr [ext_done],1
  jne bypass_advance
 advance_mode_ok:
  mov eax,dword ptr [0x00e39df4]
  test eax,eax
  jz bypass_advance
  mov eax,[eax+0x3c]
  mov ecx,dword ptr [0x00e39df8]
  test ecx,ecx
  jz bypass_advance
  mov ecx,[ecx+0x84]
  sub eax,ecx
  cmp eax,0x46d8
  je advance_slow
  cmp eax,0x5a50
  je advance_slow
  cmp dword ptr [pending_mode],2
  jne bypass_advance
  cmp eax,0x9fc
  je advance_slow
  cmp eax,0x1130
  je advance_slow
  cmp eax,0x2b50
  je advance_slow
  cmp eax,0x23a4
  je advance_slow
  cmp eax,0x3464
  je advance_slow
  cmp eax,0x307c
  je advance_slow
  cmp eax,0x6a2c
  je advance_slow
  cmp eax,0x63ac
  je advance_slow
  cmp eax,0x590c
  je advance_slow
  cmp eax,0x59b0
  je advance_slow
  cmp eax,0x1bc00
  je advance_slow
  cmp eax,0x16a8
  jne bypass_advance
 advance_slow:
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
  call trace_native_advance
  fxrstor [esp]
  mov esp,ebx
  popad
  popfd
  jmp resume_advance
 bypass_advance:
  pop ecx
  pop eax
  popfd
 resume_advance:
  mov edx,dword ptr [0x00e39df4]
  jmp dword ptr [advance_resume]
 }
}
/* An old allocation may be reused at the SAME virtual address. In that case
   never restore into it: retire bookkeeping only if the header is gone and
   neither hook nor either injected table reference remains at its old site.
   Unknown/mixed live-script states still fail closed. Keep table allocations. */
static void forget_menu(void){
 changed=0;hooks_installed=0;target=target_alloc=target_owner=0;new_table=new_owner=0;
 pending_mode=active_mode=0;
}
static int retired_reused(U32 base){
 U8 h[64]; U32 a,b,r0,r1;
 if(!readmem(base,h,64)||equal(h,header_sig,64))return 0;
 if(!readmem(base+0x160dc,&a,4)||!readmem(base+0x1a220,&b,4)||
    !readmem(base+patch_off[0],&r0,4)||!readmem(base+patch_off[2],&r1,4))return 0;
 if(a==(U32)dispatch_hook||b==(U32)ladder_hook||r1==new_values[2])return 0;
 return 1;
}
static int recover_menu(void){
 if(!changed)return 1;
 MBI m;U32 a=0,b=0;
 if(VirtualQuery((void*)target_alloc,&m,sizeof(m))==sizeof(m)&&(m.state==0x10000||m.allocation!=target_owner)){
  forget_menu();msg("MENU_RESET: old allocation gone. Automatic menu rediscovery allowed.\r\n");return 1;
 }
 if(retired_reused(target_alloc)){
  msg("MENU_RESET: old address reused; no writes to old allocation. Automatic menu rediscovery allowed.\r\n");forget_menu();return 1;
 }
 readmem(target_alloc+0x160dc,&a,4);readmem(target_alloc+0x1a220,&b,4);
 if(codecheck(2)&&readmem(target_alloc+0x160dc,&a,4)&&readmem(target_alloc+0x1a220,&b,4)){
  U32 t[30],d[7],l[4];const U32 ed[6]={0,0x07370004,0x14,0x400006d8,0x400006e4,0x14};const U32 el[3]={0x15,0x09e20001,0x15};
  if(readmem(target,t,120)&&tablekind((U8*)t)==2&&readmem(target_alloc+0x160dc,d,sizeof(d))&&readmem(target_alloc+0x1a220,l,sizeof(l))&&equal((U8*)(d+1),(U8*)ed,sizeof(ed))&&equal((U8*)(l+1),(U8*)el,sizeof(el))&&(a==original_dispatch||a==(U32)dispatch_hook)&&(b==original_ladder||b==(U32)ladder_hook)){
   if(codecheck(1)&&a==(U32)dispatch_hook&&b==(U32)ladder_hook){msg("MENU_STILL_ACTIVE: Already patched; no recovery necessary.\r\n");return 0;}
   if(!putword(target_alloc+0x160dc,original_dispatch)||!putword(target_alloc+0x1a220,original_ladder)||!restore_words()){msg("MENU_RECOVERY_FAILED: close game.\r\n");return 0;}
   changed=0;hooks_installed=0;pending_mode=active_mode=0;msg("MENU_RESET: known original/patched mixture restored and verified. Automatic menu rediscovery allowed.\r\n");return 1;
  }
 }
 {char x[256];char* q=add(x,"MENU_RECOVERY_REFUSED words:");for(int i=0;i<4;i++){U32 v=0;if(readmem(target_alloc+patch_off[i],&v,4)){*q++=' ';q=hex(q,v);}else q=add(q," unreadable");}q=add(q," hooks=");q=hex(q,a);*q++=' ';q=hex(q,b);q=add(q,"\r\n");line(x,(U32)(q-x));}
 return 0;
}
static int hook_preflight(void){
 U32 a[7],b[7],c[4];
 const U32 ea[6]={0,0x07370004,0x14,0x400006d8,0x400006e4,0x14};
 const U32 eb[6]={0,0x06270004,4,0x400006d8,0x400006e4,0x14};
 const U32 ec[4]={0x45c280,0x15,0x09e20001,0x15};
 if((U32)GetModuleHandleA(0)!=0x400000||!readmem(target_alloc+0x160dc,a,sizeof(a))||!readmem(target_alloc+0x12e54,b,sizeof(b))||!readmem(target_alloc+0x1a220,c,sizeof(c)))return 0;
 if(a[0]!=b[0]||!executable_game(a[0])||!executable_game(c[0])||!equal((U8*)(a+1),(U8*)ea,sizeof(ea))||!equal((U8*)(b+1),(U8*)eb,sizeof(eb))||!equal((U8*)c,(U8*)ec,sizeof(ec)))return 0;
 original_dispatch=a[0];original_ladder=c[0];return 1;
}
static int install_hooks(void){
 if(!hook_preflight()){msg("Selection hook preflight mismatch. No selection hooks installed.\r\n");return 0;}
 if(!putword(target_alloc+0x160dc,(U32)dispatch_hook)||!putword(target_alloc+0x1a220,(U32)ladder_hook)){
  int x=putword(target_alloc+0x160dc,original_dispatch);int y=putword(target_alloc+0x1a220,original_ladder);if(!x||!y)menu_fault=1;msg(x&&y?"Selection hook install failed; restored.\r\n":"Selection hook rollback failed; CLOSE GAME.\r\n");return 0;
 }
 hooks_installed=1;msg("Selection hooks installed: dispatch + ladder entry. Both forward unchanged.\r\n");return 1;
}
static int remove_hooks(void){
 if(!hooks_installed)return 1;
 U32 a,b;if(!readmem(target_alloc+0x160dc,&a,4)||!readmem(target_alloc+0x1a220,&b,4)||a!=(U32)dispatch_hook||b!=(U32)ladder_hook)return 0;
 int x=putword(target_alloc+0x160dc,original_dispatch),y=putword(target_alloc+0x1a220,original_ladder);if(!x||!y)return 0;hooks_installed=0;return 1;
}
static void apply_label(void){
 U32 t[30],rows[35],check[35],n=0;
 if(changed)return;
 if(!target||!codecheck(0)||!readmem(target,t,120)||tablekind((U8*)t)!=2||!hook_preflight()){msg("AUTO_MENU_REFUSED: menu preflight mismatch.\r\n");return;}
 U32 global=target-0x3a4,table=allocate_table(global);if(!table||table<global||table-global>=0x40000000UL){msg("AUTO_MENU_REFUSED: no representable allocation.\r\n");return;}
 for(int i=0;i<7;i++)for(int j=0;j<5;j++)rows[5*i+j]=t[5*(i==2?0:(i>2?i-1:i))+j];
 rows[10]=(U32)endless_key;rows[11]=(U32)endless_desc;
 if(!WriteProcessMemory(GetCurrentProcess(),(void*)table,rows,sizeof(rows),&n)||n!=sizeof(rows)||!readmem(table,check,sizeof(check))||!equal((U8*)rows,(U8*)check,sizeof(rows))){msg("AUTO_MENU_REFUSED: table write not verified.\r\n");return;}
 /* Snapshot resolved call operands for an exact rollback. */
 for(int i=0;i<4;i++)if(!readmem(target_alloc+patch_off[i],&old_values[i],4)){msg("AUTO_MENU_REFUSED: operand snapshot failed.\r\n");return;}
 if(old_values[0]!=0x400003a4||old_values[1]!=6||old_values[2]!=target||old_values[3]!=6){msg("AUTO_MENU_REFUSED: operand snapshot mismatch.\r\n");return;}
 msg("AUTO_MENU_CALL_READY: original VM computed both pointers; only call table and row count will change.\r\n");
 new_values[0]=old_values[0];new_values[1]=old_values[1];new_values[2]=table;new_values[3]=7;
 if(!codecheck(0)){msg("AUTO_MENU_REFUSED: code changed during preparation.\r\n");return;}
 for(int i=2;i<4;i++){if(!putword(target_alloc+patch_off[i],new_values[i])){int ok=restore_words();if(!ok)menu_fault=1;msg(ok?"AUTO_MENU_WRITE_FAILED; rollback verified.\r\n":"AUTO_MENU_WRITE_FAILED; rollback not verified, close game.\r\n");return;}}
 if(!codecheck(1)){int ok=restore_words();if(!ok)menu_fault=1;msg(ok?"AUTO_MENU_VERIFY_FAILED; rollback verified.\r\n":"AUTO_MENU_VERIFY_FAILED; close game.\r\n");return;}
 changed=1;if(!install_hooks()){if(restore_words()){changed=0;msg("AUTO_MENU_ROLLBACK: original menu restored.\r\n");}else{menu_fault=1;msg("AUTO_MENU_ROLLBACK_FAILED: close game.\r\n");}return;}report_patch("AUTO_MENU_APPLIED: seven rows; ENDLESS cycle prototype; LADDER unchanged.");
}
static int readable(MBI* m){U32 p=m->protect&0xff;return m->state==0x1000&&!(m->protect&0x100)&&(p==2||p==4||p==8||p==0x20||p==0x40||p==0x80);}
static int valid_char(const U8* p){const char* pref="CHAR_";for(int i=0;i<5;i++){U8 c=p[i];if(c>='a'&&c<='z')c-=32;if(c!=(U8)pref[i])return 0;}for(int i=5;i<64;i++){U8 c=p[i];if(!c)return i>5;if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'))return 0;}return 0;}
/* Hook the final script call, after the engine has resolved its operands.
   Never change the two earlier setup instructions. */
static int menu_hook_words(U32 base,int mixed){
 U32 a[7],b[7],c[4];
 const U32 ea[6]={0,0x07370004,0x14,0x400006d8,0x400006e4,0x14};
 const U32 eb[6]={0,0x06270004,4,0x400006d8,0x400006e4,0x14};
 const U32 ec[3]={0x15,0x09e20001,0x15};
 if(!readmem(base+0x160dc,a,sizeof(a))||!readmem(base+0x12e54,b,sizeof(b))||!readmem(base+0x1a220,c,sizeof(c)))return 0;
 return b[0]==0x458b00&&(a[0]==b[0]||(mixed&&a[0]==(U32)dispatch_hook))&&(c[0]==0x45c280||(mixed&&c[0]==(U32)ladder_hook))&&equal((U8*)(a+1),(U8*)ea,sizeof(ea))&&equal((U8*)(b+1),(U8*)eb,sizeof(eb))&&equal((U8*)(c+1),(U8*)ec,sizeof(ec));
}
static const char* menu_candidate_failure(U32 base){
 U32 t[30];U8 h[64];int mixed=(base==target_alloc&&changed);
 if(!menu_storage(base))return "storage ranges";
 if(!readmem(base,h,64)||!equal(h,header_sig,64))return "header";
 if(!codecheck_at(base,mixed?2:0))return "bytecode";
 if(!readmem(base+0xa590,t,sizeof(t))||tablekind((U8*)t)!=2)return "table or string relocation";
 if(!menu_hook_words(base,mixed))return "selection hook signatures";
 return 0;
}
static int old_menu_gone(U32 base){MBI m;if(!base)return 1;if(VirtualQuery((void*)base,&m,sizeof(m))!=sizeof(m))return 0;return m.state==0x10000||m.allocation!=target_owner||retired_reused(base);}
static __declspec(noinline) void trace_menu_open(void){
 U32 vm=0,ip=0,ctx=0,g=0,base=0,op=0,owner=0;
 if(menu_fault||!readmem(0x00e39df4,&vm,4)||!vm||!readmem(vm+0x3c,&ip,4)||!readmem(0x00e39df8,&ctx,4)||!ctx||!readmem(ctx+0x84,&g,4)||g<0x1a1ec)return;
 base=g-0xa1ec;
 if(ip!=base+0xe7e0||!readmem(base+0xe7d8,&op,4)||op!=original_menu_open)return;
 const char* why=menu_candidate_failure(base);if(why)return;
 owner=menu_storage(base);if(!owner)return;
 if(changed&&base==target_alloc&&owner!=target_owner){forget_menu();msg("AUTO_MENU_RESET: same script address, new allocation; no writes.\r\n");}
 /* This is an actual offline FIGHT -> 1 PLAYER entry, not a stale scan. */
 difficulty_release();
 pending_mode=active_mode=0;mode_serial++;
 if(changed&&base==target_alloc&&codecheck(1)&&hooks_installed){
  U32 a=0,b=0;if(readmem(base+0x160dc,&a,4)&&readmem(base+0x1a220,&b,4)&&a==(U32)dispatch_hook&&b==(U32)ladder_hook){msg("AUTO_MENU_ALREADY_ACTIVE\r\n");return;}
 }
 if(changed&&base!=target_alloc){if(!old_menu_gone(target_alloc)){msg("AUTO_MENU_REFUSED: previous menu still live.\r\n");return;}forget_menu();msg("AUTO_MENU_RESET: previous allocation retired without writes.\r\n");}
 if(changed&&!recover_menu()){msg("AUTO_MENU_REFUSED: mixed state not recoverable.\r\n");return;}
 target_alloc=base;target_owner=owner;target=base+0xa590;
 if(owner!=base)msg("AUTO_MENU_EMBEDDED: verified script inside allocation.\r\n");
 if(!codecheck(0)||!menu_hook_words(base,0)){msg("AUTO_MENU_REFUSED: final preflight.\r\n");return;}
 msg("AUTO_MENU_VM_ENTRY\r\n");apply_label();
}
#include "boss_results_gate.h"
/* Reuse the OP_03E entry hook. No persistent script modifications.
   Preserve the caller's already-advanced IP and condition, and do not
   intercept the private cross-context loss results stream (OP_040). */
static __declspec(noinline) int try_menu_skip(void){
 U32 vm=0,ip=0,ctx=0,g=0;
 if(!readmem(0xe39df4,&vm,4)||!vm||!readmem(vm+0x3c,&ip,4)||!readmem(0xe39df8,&ctx,4)||!ctx||!readmem(ctx+0x84,&g,4))return 0;
 if(ip!=g+BOSS_RESULTS_DELTA)return try_auto_difficulty();
 if(pending_mode!=2||result_phase||!difficulty_owned||difficulty_serial!=mode_serial||native_advance_status!=5||g<0x138e4||g>0x7ff00000)return 0;
 U32 base=g-0x38e4,next=0,desc=0,locals=0,player=0,h[16],c[10],fn[4];MBI m;
 if(!gameinfo_import(ctx)||VirtualQuery((void*)base,&m,sizeof(m))!=sizeof(m)||!m.allocation||!menu_range(base,64,m.allocation)||!menu_range(base+BOSS_RESULTS_SITE,sizeof(c),m.allocation)||!readmem(base,h,sizeof(h))||!readmem(base+BOSS_RESULTS_SITE,c,sizeof(c))||!readmem(vm+8,&next,4)||!readmem(vm+0x30,&desc,4)||!desc||!readmem(desc,fn,sizeof(fn))||!readmem(vm+0x10,&locals,4)||!locals||!readmem(locals+0xc,&player,4)||!boss_results_gate(pending_mode,result_phase,difficulty_owned,difficulty_serial==mode_serial,base,ip,next,h,c,fn,player)){
  msg("ENDLESS_BOSS_STOCK_RESULTS_REFUSED: context or signature.\r\n");return 0;
 }
 msg("ENDLESS_BOSS_STOCK_RESULTS_SKIPPED: round_over call only; no completion reward prefix.\r\n");return 1;
}
/* Native opcode dispatch: only take the slow path when the VM IP is exactly
   global+0x45f4. The complete header/bytecode/row checks remain in C.
   Replay the five displaced bytes on every path. Preserve CPU state. */
static __declspec(naked) void menu_open_hook(void){
 __asm {
  pushfd
  push eax
  push ecx
  mov eax, dword ptr [0x00e39df4]
  test eax, eax
  jz bypass
  mov eax, [eax+0x3c]
  mov ecx, dword ptr [0x00e39df8]
  test ecx, ecx
  jz bypass
  mov ecx, [ecx+0x84]
  sub eax, ecx
  cmp eax, 0x45f4
  je menu_slow
  cmp dword ptr [pending_mode],2
  jne bypass
  cmp eax,0x81b4
  je difficulty_slow
  cmp eax,0xab68
  je difficulty_slow
  cmp eax,0xacd0
  je difficulty_slow
  cmp eax,0x2440c
  je difficulty_slow
  cmp eax,0x24574
  je difficulty_slow
  jmp bypass
 menu_slow:
  pop ecx
  pop eax
  popfd
  pushfd
  pushad
  mov ebx, esp
  sub esp, 528
  and esp, -16
  fxsave [esp]
  cld
  call trace_menu_open
  fxrstor [esp]
  mov esp, ebx
  popad
  popfd
  jmp resume_native
 difficulty_slow:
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
  call try_menu_skip
  test eax,eax
  jnz difficulty_skip
  fxrstor [esp]
  mov esp,ebx
  popad
  popfd
  jmp resume_native
 difficulty_skip:
  fxrstor [esp]
  mov esp,ebx
  popad
  popfd
  ret
  bypass:
  pop ecx
  pop eax
  popfd
  resume_native:
  mov eax, dword ptr [0x00e39df4]
  jmp dword ptr [native_resume]
 }
}
#include "native_gate.h"
/* Exact executable signature, aligned atomic eight-byte exchange preserving
   the next instruction. Install at DLL process attach, before worker scans. */
static int exchange8(U32 site,U32 oldlo,U32 oldhi,U32 newlo,U32 newhi){
 U8 ok;
 __asm {push ebx}
 __asm {push esi}
 __asm {mov esi, site}
 __asm {mov eax, oldlo}
 __asm {mov edx, oldhi}
 __asm {mov ebx, newlo}
 __asm {mov ecx, newhi}
 __asm {lock cmpxchg8b qword ptr [esi]}
 __asm {setz ok}
 __asm {pop esi}
 __asm {pop ebx}
 return ok;
}
static U32 install_native_menu(void){
 U8 old[16],patch[8],check[8];U32 prot=0,ignored=0,site=0x45c280;
 if((U32)GetModuleHandleA(0)!=0x400000||!executable_game(site)||!readmem(site,old,sizeof(old))||!native_gate(old))return 1;
 make_native_patch(patch,site,(U32)menu_open_hook);
 if(!VirtualProtect((void*)site,8,0x40,&prot))return 2;
 int installed=exchange8(site,word(old),word(old+4),word(patch),word(patch+4));
 int flushed=FlushInstructionCache(GetCurrentProcess(),(void*)site,8);
 int restored=VirtualProtect((void*)site,8,prot,&ignored);
 if(!installed)return 3;
 if(!readmem(site,check,8)||!equal(check,patch,8)||!flushed||!restored)return 4;
 return 5;
}
static U32 install_native_advance(void){
 U8 old[16],patch[8],check[8];U32 prot=0,ignored=0,site=0x459910;
 if((U32)GetModuleHandleA(0)!=0x400000||!executable_game(site)||!readmem(site,old,sizeof(old))||!advance_native_gate(old))return 1;
 make_advance_patch(patch,site,(U32)native_advance_hook);
 if(!VirtualProtect((void*)site,8,0x40,&prot))return 2;
 int installed=exchange8(site,word(old),word(old+4),word(patch),word(patch+4));
 int flushed=FlushInstructionCache(GetCurrentProcess(),(void*)site,8);
 int restored=VirtualProtect((void*)site,8,prot,&ignored);
 if(!installed)return 3;
 if(!readmem(site,check,8)||!equal(check,patch,8)||!flushed||!restored)return 4;
 return 5;
}
static U32 install_visual_hook(U32 site,U32 dest,U32 displaced,const U8 signature[16]){
 U8 old[16],patch[8],check[8];U32 prot=0,ignored=0;
 if((U32)GetModuleHandleA(0)!=0x400000||!executable_game(site)||!readmem(site,old,sizeof(old))||!equal(old,signature,16))return 1;
 copy_n(patch,old,8);U32 rel=dest-site-5;patch[0]=0xe9;set32(patch+1,rel);for(U32 i=5;i<displaced;i++)patch[i]=0x90;
 if(!VirtualProtect((void*)site,8,0x40,&prot))return 2;
 int installed=exchange8(site,word(old),word(old+4),word(patch),word(patch+4));
 int flushed=FlushInstructionCache(GetCurrentProcess(),(void*)site,8),restored=VirtualProtect((void*)site,8,prot,&ignored);
 if(!installed)return 3;
 if(!readmem(site,check,8)||!equal(check,patch,8)||!flushed||!restored)return 4;
 return 5;
}
static void install_visual(void){
 static const U8 ptrsig[16]={0x53,0x8b,0x1d,0xf4,0x9d,0xe3,0x00,0x56,0x57,0x8b,0x7b,0x3c,0x8b,0x77,0x08,0x6a};
 static const U8 numsig[16]={0x56,0x6a,0x02,0x6a,0x20,0x6a,0x10,0x6a,0x02,0xe8,0x72,0xfc,0xff,0xff,0x6a,0x08};
 visual_pos_status=install_visual_hook(0x458b00,(U32)visual_pos_hook,7,ptrsig);
 if(visual_pos_status==5)visual_num_status=install_visual_hook(0x458cb0,(U32)visual_num_hook,5,numsig);
}
/* Preserve module lifetime without a polling/debug worker. */
static U32 __stdcall worker(void* unused){(void)unused;void* pin=0;GetModuleHandleExA(5,(const char*)worker,&pin);return 0;}
int __stdcall DllMain(void* module,U32 reason,void* reserved){(void)module;(void)reserved;if(reason==1){native_menu_status=install_native_menu();if(native_menu_status==5)native_advance_status=install_native_advance();if(native_advance_status==5)install_visual();HANDLE t=CreateThread(0,0,worker,0,0,0);if(t)CloseHandle(t);}return 1;}
