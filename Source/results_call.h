#include "results_call_gate.h"
#include "results_screen_gate.h"
#include "result_accept_gate.h"
/* Guarded private instruction stream, based on the verified pre2 return test.
   Native cross-context call prepares the original frame. Redirect its first
   instruction BEFORE control returns to VM dispatch, bypassing reward prefix. */
static U32 result_thunk[10],result_vm,result_caller,result_callee,result_callee_id,result_return,result_serial,result_phase,result_condition,result_frame[4];
static U32 result_base,result_descriptor,result_player,result_wins,result_best,result_ui_done;
static U32 result_accept_site,result_accept_armed,result_accept_logged,result_accept_installed;
static U32 result_fade_stream[11],result_fade_pending,result_fade_condition,result_fade_frame[4];
static void __cdecl result_call_prepare(void);
static int result_accept_disarm(void);
static void __cdecl result_call_return(void);
static int result_native_ok(void){
 const U8 call[16]={0xa1,0xf4,0x9d,0xe3,0x00,0x8b,0x40,0x3c,0x8b,0x48,0x08,0x8b,0x50,0x0c,0x56,0x8b};
 const U8 frame[16]={0x55,0x8b,0xec,0x8b,0x0d,0xf4,0x9d,0xe3,0x00,0x53,0x57,0x56,0x83,0xc1,0x20,0xe8};
 return ext_signature(0x45c1f0,call)&&ext_signature(0x45c090,frame);
}
static int result_preflight(U32 vm,U32 ctx,U32 dest,U32 base,U32 entry,U32 player){
 U32 fn[12],start[10],post[12],end=1,v[18],current=0,a=0,b=0,t=0;MBI m;
 if(!gameinfo_import(ctx)||!gameinfo_import(dest)||!result_native_ok()||!readmem(entry,fn,sizeof(fn))||!readmem(base+RESULT_ENTRY_OFF,start,sizeof(start))||!readmem(base+RESULT_POST_OFF,post,sizeof(post))||!readmem(base+RESULT_END_OFF,&end,4)||!result_screen_gate(fn,start,post,end,base)){msg("RESULTS_PREFLIGHT_SIGNATURE_FAILED\r\n");return 0;}
 if(!readmem(vm+8,v,sizeof(v))||v[9]!=1||!result_stack_gate(v[1],v[2],v[3],v[4],v[17],RESULT_FRAME_BYTES)||VirtualQuery((void*)v[3],&m,sizeof(m))!=sizeof(m)||!menu_range(v[3],RESULT_FRAME_BYTES,m.allocation)){msg("RESULTS_PREFLIGHT_STACK_FAILED\r\n");return 0;}
 if(VirtualQuery((void*)(vm+8),&m,sizeof(m))!=sizeof(m)||!menu_range(vm+8,4,m.allocation)){msg("RESULTS_PREFLIGHT_VM_FAILED\r\n");return 0;}
 /* GameInfo player at +80f4 is read by the stock ladder before cleanup;
    B40/B44 are also used by the stock results input/cleanup sequence. */
 if(!readmem(GAMEINFO_ADDR+0x80f4,&current,4)||!player||current!=player||!readmem(player+0xb40,&a,4)||!a||!readmem(a+4,&t,4)||!readmem(player+0xb44,&b,4)||(b&&!readmem(b+4,&t,4))){msg("RESULTS_PREFLIGHT_PLAYER_FAILED\r\n");return 0;}
 return 1;
}
static void __cdecl result_call_prepare(void){
 U32 vm=0,ctx=0,v[18],id=0;
 if(!readmem(0xe39df4,&vm,4)||vm!=result_vm||!readmem(vm+8,v,sizeof(v)))return;
 if(v[0]!=(U32)&result_thunk[6]||v[13]!=(U32)&result_thunk[2])return;
 if(result_phase!=1||result_serial!=mode_serial||pending_mode!=2||!readmem(0xe39df8,&ctx,4)||ctx!=result_caller||!readmem(result_callee+4,&id,4)||id!=result_callee_id||!result_preflight(vm,ctx,result_callee,result_base,result_descriptor,result_player)){
  putword(vm+8,result_return);result_phase=0;msg("RESULTS_SCREEN_REFUSED: prepare context, player or stack.\r\n");return;
 }
 result_condition=v[5];result_frame[0]=v[2];result_frame[1]=v[3];result_frame[2]=v[4];result_frame[3]=v[10];result_phase=2;
 msg("RESULTS_SCREEN_ENTER: preparing stock one-argument frame.\r\n");
 ((void (__cdecl *)(void))0x45c1f0)();
 /* No VM instruction executes during the native call. The same VM's next
    IP was validated writable before the synchronous call. Never run the
    reward prefix, even if the new frame verification fails. */
 U32 now=*(volatile U32*)0xe39df4,live=*(volatile U32*)0xe39df8;
 if(now==vm&&live==result_callee){
  U32 next=*(volatile U32*)(vm+8),desc=*(volatile U32*)(vm+0x30),loc=*(volatile U32*)(vm+0x10),arg=0;
  int valid=next==result_base+RESULT_ENTRY_OFF&&desc==result_descriptor&&loc==result_frame[1]&&readmem(loc,&arg,4)&&arg==result_player;
  *(volatile U32*)(vm+8)=result_base+(valid?RESULT_POST_OFF:RESULT_END_OFF);
  msg(valid?"RESULTS_SCREEN_REWARDS_BYPASSED: entering stock UI.\r\n":"RESULTS_SCREEN_FRAME_REFUSED: return without executing reward prefix.\r\n");
 }else if(now==vm&&live==result_caller){
  *(volatile U32*)(vm+8)=result_return;*(volatile U32*)(vm+0x1c)=result_condition;result_phase=0;msg("RESULTS_SCREEN_CALL_REFUSED: caller retained.\r\n");
 }else msg("RESULTS_SCREEN_UNEXPECTED_CONTEXT.\r\n");
}
static void __cdecl result_call_return(void){
 U32 vm=0,ctx=0,v[18];
 if(!readmem(0xe39df4,&vm,4)||vm!=result_vm||!readmem(vm+8,v,sizeof(v)))return;
 if(v[13]!=(U32)&result_thunk[8])return;
 if(result_phase==2&&result_serial==mode_serial&&readmem(0xe39df8,&ctx,4)&&ctx==result_caller&&v[2]==result_frame[0]&&v[3]==result_frame[1]&&v[4]==result_frame[2]&&v[10]==result_frame[3]){
  int restored=putword(vm+0x1c,result_condition);
  result_accept_disarm();
  if(putword(vm+8,result_return)){msg(restored?"RESULTS_SCREEN_RETURN: original frame and condition restored.\r\n":"RESULTS_SCREEN_CONDITION_RESTORE_FAILED.\r\n");result_phase=0;return;}
 }
 msg("RESULTS_SCREEN_RETURN_REFUSED: unexpected VM frame.\r\n");
}
static void result_try_call(U32 vm,U32 ctx,U32 dest,U32 base,U32 functions){
 U32 entry=0,v[18],id=0,player=0;
 if(result_phase||pending_mode!=2||!readmem(dest+4,&id,4)||!id||!readmem(functions+4*(0x4b-1),&entry,4)||!entry||!readmem(GAMEINFO_ADDR+0x80f4,&player,4)||!result_preflight(vm,ctx,dest,base,entry,player)||!readmem(vm+8,v,sizeof(v))){msg("RESULTS_SCREEN_REFUSED: preflight; original exit.\r\n");return;}
 result_vm=vm;result_caller=ctx;result_callee=dest;result_callee_id=id;result_return=v[0];result_serial=mode_serial;
 result_base=base;result_descriptor=entry;result_player=player;result_wins=cycle_serial==mode_serial?cycle_wins:0;result_best=record_best_wins;result_ui_done=0;result_fade_pending=0;result_accept_armed=result_accept_logged=0;
 result_thunk[0]=(U32)result_call_prepare;result_thunk[1]=0x15;result_thunk[2]=0x00f40003;result_thunk[3]=dest;result_thunk[4]=0x4b;result_thunk[5]=player;
 result_thunk[6]=(U32)result_call_return;result_thunk[7]=0;result_thunk[8]=0x00f40000;result_thunk[9]=0;
 result_phase=1;
 if(!putword(vm+8,(U32)result_thunk)){U32 now=0;if(!readmem(vm+8,&now,4)||now!=(U32)result_thunk){result_phase=0;msg("RESULTS_SCREEN_REFUSED: next IP not verified.\r\n");return;}}
 msg("RESULTS_SCREEN_ARMED: original OP_04C then private result stream.\r\n");
}
/* The stock screen has already initialized all row handles at this site.
   Keep its accurate native rows; replace only matches-lost, koins and final
   row, then bypass the stock title assignment and preserve the original Accept label and animation. */
static int result_movie(U32 ptr,U32* movie,U32* set,U32* get,char prefix[96]){
 U32 vt=0,fn=0,path=0,plen=0,root=0,mvt=0;char s[96];
 if(!ptr||!ext_signature(0x4d65b0,ext_root_sig)||!ext_signature(0xa63b70,ext_rel_sig)||!readmem(ptr,&vt,4)||vt<0x00c00000||vt>=0x00de0000||!readmem(vt,&fn,4)||!executable_game(fn)||!readmem(ptr+8,&path,4)||!readmem(ptr+0xc,&plen,4)||!plen||!ext_text(path,s))return 0;
 const char* const names[]={"Stats","_root.Stats",".Stats","_level0.Stats"};
 int match=0;for(U32 i=0;i<4;i++){char want[96],*p=add(want,names[i]);p=add(p,".Title.varText");*p=0;if(ext_equal(s,want)){*add(prefix,names[i])=0;match=1;break;}}
 if(!match){char b[160],*p=add(b,"RESULTS_UI_PATH: ");p=add(p,s);p=add(p,"\r\n");line(b,(U32)(p-b));return 0;}
 root=(U32)((ExtRoot)0x4d65b0)((void*)ptr);
 return root&&readmem(root+0x58,movie,4)&&*movie&&readmem(*movie,&mvt,4)&&mvt==0xd92ba8&&readmem(mvt+0x40,set,4)&&readmem(mvt+0x44,get,4)&&*set==0xac7810&&*get==0xab7b90&&executable_game(*set)&&executable_game(*get);
}
/* Scoped fallback only in the stock results wait loop. No hotkey thread,
   no renderer hook and no writes to the controller state. */
typedef short (__stdcall *ResultKey)(int);
typedef void* (__stdcall *ResultForeground)(void);
typedef U32 (__stdcall *ResultWindowPid)(void*,U32*);
typedef U32 (__stdcall *ResultPad)(U32,void*);
static ResultKey result_key;
static ResultForeground result_foreground;
static ResultWindowPid result_window_pid;
static ResultPad result_pad;
static int result_accept_disarm(void){
 if(!result_accept_installed)return 1;
 U32 w=0;if(!readmem(result_accept_site,&w,4))return 0;
 if(w==0x458ae0){result_accept_installed=0;return 1;}
 if(w!=result_accept_installed)return 0;
 if(!putword(result_accept_site,0x458ae0))return 0;
 result_accept_installed=0;return 1;
}
static void __cdecl result_accept_wait(void){
 /* Native OP_006 must run first, preserving native controller behavior. */
 ((void (__cdecl *)(void))0x458ae0)();
 U32 vm=0,ctx=0,v[18],words[8],cond=0;
 if(!result_accept_installed||result_phase!=2||result_serial!=mode_serial||pending_mode!=2||!readmem(0xe39df4,&vm,4)||vm!=result_vm||!readmem(0xe39df8,&ctx,4)||ctx!=result_callee||!readmem(vm+8,v,sizeof(v))||v[0]!=result_accept_site+16||v[13]!=result_accept_site+8||v[10]!=result_descriptor||!readmem(result_accept_site,words,sizeof(words))||!result_accept_gate(words,result_accept_installed))return;
 cond=v[5];
 if(!result_accept_logged){result_accept_logged=1;msg("RESULTS_ACCEPT_WAIT_ENTER\r\n");}
 if(!cond){result_accept_disarm();msg("RESULTS_ACCEPT_NATIVE\r\n");return;}
 U32 pid=0,available=0,down=0;void* wnd=result_foreground?result_foreground():0;
 int foreground=wnd&&result_window_pid&&result_window_pid(wnd,&pid)&&pid==GetCurrentProcessId();
 if(foreground){
  if(result_key){available|=1;if(result_key(0x0d)&0x8000)down|=1;}
  if(result_pad)for(U32 i=0;i<4;i++){struct {U32 packet;unsigned short buttons;U8 lt,rt;short lx,ly,rx,ry;} st;
   if(!result_pad(i,&st)){U32 bit=2UL<<i;available|=bit;if(st.buttons&0x1000)down|=bit;}}
 }
 if(result_accept_edge(&result_accept_armed,available,down,foreground)){
  /* OP_03C jumps to the original cleanup on zero. Restore the exact
     opcode before releasing the loop; do not jump over stock cleanup. */
  if(putword(vm+0x1c,0)){result_accept_disarm();msg("RESULTS_ACCEPT_FALLBACK: original cleanup.\r\n");}
  else msg("RESULTS_ACCEPT_FALLBACK_REFUSED\r\n");
 }
}
static int result_arm_accept(void){
 U32 words[8];MBI m;const U8 test[16]={0x6a,0x02,0x6a,0x01,0x6a,0x00,0xe8,0x45,0xfe,0xff,0xff,0x8b,0x0d,0xf4,0x9d,0xe3};
 U32 site=result_base+RESULT_WAIT_OFF;
 if(result_accept_installed||!ext_signature(0x458ae0,test)||VirtualQuery((void*)site,&m,sizeof(m))!=sizeof(m)||!menu_range(site,sizeof(words),m.allocation)||!readmem(site,words,sizeof(words))||!result_accept_gate(words,0x458ae0)||site+32+words[7]*4!=result_base+RESULT_CLEANUP_OFF){msg("RESULTS_ACCEPT_ARM_REFUSED: signature.\r\n");return 0;}
 void* user=GetModuleHandleA("user32.dll");void* pad=GetModuleHandleA("xinput1_3.dll");
 if(user){result_key=(ResultKey)GetProcAddress(user,"GetAsyncKeyState");result_foreground=(ResultForeground)GetProcAddress(user,"GetForegroundWindow");result_window_pid=(ResultWindowPid)GetProcAddress(user,"GetWindowThreadProcessId");}
 if(pad)result_pad=(ResultPad)GetProcAddress(pad,"XInputGetState");
 if(!result_foreground||!result_window_pid||(!result_key&&!result_pad)){msg("RESULTS_ACCEPT_ARM_REFUSED: input API.\r\n");return 0;}
 result_accept_site=site;result_accept_installed=(U32)result_accept_wait;
 if(!putword(site,result_accept_installed)){U32 actual=0;if(!readmem(site,&actual,4)||actual!=result_accept_installed){result_accept_installed=0;msg("RESULTS_ACCEPT_ARM_REFUSED: write.\r\n");return 0;}}
 msg("RESULTS_ACCEPT_ARMED: scoped Enter / A fallback.\r\n");return 1;
}
/* Keep the stock UI initialization and call the existing cross-script
   fade routine, rather than altering the renderer or GFx timeline.
   Native OP_03F saves a return address pointing at our callback. */
static void __cdecl result_fade_done(void){
 U32 vm=0,ctx=0,v[18];
 if(!readmem(0xe39df4,&vm,4)||vm!=result_vm||!readmem(vm+8,v,sizeof(v))||v[13]!=(U32)&result_fade_stream[9])return;
 if(result_fade_pending&&result_phase==2&&result_serial==mode_serial&&pending_mode==2&&readmem(0xe39df8,&ctx,4)&&ctx==result_callee&&v[10]==result_descriptor&&v[2]==result_fade_frame[0]&&v[3]==result_fade_frame[1]&&v[4]==result_fade_frame[2]&&v[10]==result_fade_frame[3]){
  int restored=putword(vm+0x1c,result_fade_condition);
  if(putword(vm+8,result_base+RESULT_PROMPT_OFF)){result_arm_accept();result_fade_pending=0;msg(restored?"RESULTS_FADE_RETURN: original Accept path.\r\n":"RESULTS_FADE_CONDITION_RESTORE_FAILED.\r\n");return;}
 }
 msg("RESULTS_FADE_RETURN_REFUSED: unexpected VM frame.\r\n");
}
static int result_arm_fade(U32 vm,U32 ctx){
 U32 code[7],imports=0,entry=0,d[7],v[18];MBI m;
 const U8 native[16]={0x55,0x8b,0xec,0xa1,0xf4,0x9d,0xe3,0x00,0x8b,0x48,0x3c,0x8b,0x41,0x04,0x83,0xec};
 if(result_fade_pending||!ext_signature(0x45d520,native)||!readmem(result_base+RESULT_FADE_CALL_OFF,code,sizeof(code))||!readmem(ctx+0x94,&imports,4)||!imports||!readmem(imports+9*4,&entry,4)||!entry||!readmem(entry,d,sizeof(d))||!result_fade_gate(code,d)||!(d[1]==0x41||str_at(d[1],"utils.mko"))||!readmem(vm+8,v,sizeof(v))||v[10]!=result_descriptor||v[9]!=1||!result_stack_gate(v[1],v[2],v[3],v[4],v[17],RESULT_FADE_STACK_RESERVE)||VirtualQuery((void*)v[3],&m,sizeof(m))!=sizeof(m)||!menu_range(v[3],RESULT_FADE_STACK_RESERVE,m.allocation)){
  msg("RESULTS_FADE_REFUSED: import, call signature or stack.\r\n");return 0;
 }
 for(U32 i=0;i<7;i++)result_fade_stream[i]=code[i];
 result_fade_stream[7]=(U32)result_fade_done;result_fade_stream[8]=0;result_fade_stream[9]=0x0f6e0000;result_fade_stream[10]=0;
 result_fade_condition=v[5];result_fade_frame[0]=v[2];result_fade_frame[1]=v[3];result_fade_frame[2]=v[4];result_fade_frame[3]=v[10];result_fade_pending=1;
 if(!putword(vm+8,(U32)result_fade_stream)){U32 n=0;if(!readmem(vm+8,&n,4)||n!=(U32)result_fade_stream){result_fade_pending=0;msg("RESULTS_FADE_REFUSED: next IP not verified.\r\n");return 0;}}
 msg("RESULTS_FADE_ARMED: stock fade_from_black, UI included.\r\n");return 1;
}
static void result_screen_ui(U32 vm,U32 ip,U32 ctx,U32 g){
 if(result_phase!=2||result_ui_done||result_serial!=mode_serial||pending_mode!=2||vm!=result_vm||ctx!=result_callee||g!=result_base+0x38e4||ip!=g+RESULT_UI_DELTA)return;
 U32 next=0,code[5],prompt[7],desc=0,loc=0,ptr=0,movie=0,set=0,get=0;char prefix[96];
 result_ui_done=1;
 if(!readmem(vm+8,&next,4)||!readmem(ip-8,code,sizeof(code))||!readmem(result_base+RESULT_PROMPT_OFF,prompt,sizeof(prompt))||!result_ui_gate(code,next,result_base,prompt)||!executable_game(prompt[3])||!(prompt[4]==0x1729||str_at(prompt[4],"Ladder"))||!(prompt[5]==0x1885||str_at(prompt[5],"Accept"))||!readmem(vm+0x30,&desc,4)||desc!=result_descriptor||!readmem(vm+0x10,&loc,4)||!readmem(loc+8,&ptr,4)||!result_movie(ptr,&movie,&set,&get,prefix)){msg("RESULTS_UI_REFUSED: stock presentation retained.\r\n");return;}
 const char* const fields[]={"Title.varText","Row_2.Col_0.varText","Row_2.Col_1.varText","Row_3.Col_0.varText","Row_3.Col_1.varText","Row_8.Col_0.varText","Row_8.Col_1.varText","Row_9.Col_0.varText","Row_9.Col_1.varText"};
 char wins[16],best[16],bosses[16],defeated[16],paths[9][128];
 record_decimal(wins,result_wins);record_decimal(best,result_best);record_decimal(bosses,test_boss_count(test_active_offset(),result_wins));record_decimal(defeated,test_floor(result_wins+1));
 const char* values[]={"ENDLESS LADDER","TOTAL WINS:",wins,"DEFEATED ON:",defeated,(record_start_serial==mode_serial&&result_wins>record_start_best)?"NEW RECORD!":"BEST RECORD:",best,"BOSSES DEFEATED:",bosses};
 ExtValue old[9];U32 count=0,changed=0;int ok=1;
 for(U32 i=0;i<9;i++){old[i].iface=old[i].type=old[i].data.ptr=0;ext_path(paths[i],prefix,fields[i],"");}
 for(U32 i=0;i<9;i++){int got=((ExtGet)get)((void*)movie,&old[i],paths[i]);count=i+1;if(!got||!stats_value_ok(&old[i])){ok=0;break;}}
 if(ok)for(U32 i=0;i<9;i++){changed=i+1;if(!ext_settext(movie,set,paths[i],values[i])){ok=0;break;}}
 if(ok&&!result_arm_fade(vm,ctx)){if(!putword(vm+8,result_base+RESULT_PROMPT_OFF)){U32 n=0;if(!readmem(vm+8,&n,4)||n!=result_base+RESULT_PROMPT_OFF)ok=0;}if(ok)result_arm_accept();}
 if(!ok){for(U32 i=0;i<changed;i++)((ExtSet)set)((void*)movie,paths[i],&old[i],0);msg("RESULTS_UI_REFUSED: stock presentation retained.\r\n");}
 else msg("RESULTS_UI_APPLIED: title, wins, best, bosses; stock Accept retained.\r\n");
 for(U32 i=0;i<count;i++)stats_release_value(&old[i]);
}
