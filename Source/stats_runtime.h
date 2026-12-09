#include "stats_gate.h"
static U32 stats_last_serial=0xffffffffUL,stats_last_wins=0xffffffffUL,stats_last_best=0xffffffffUL,stats_refused_serial=0xffffffffUL,stats_refused_reason=0xffffffffUL;
static void stats_refuse(U32 code){if(stats_refused_serial!=mode_serial||stats_refused_reason!=code){stats_refused_serial=mode_serial;stats_refused_reason=code;ext_log("ENDLESS_STATS_UI_REFUSED",code);}}
static void stats_release_value(ExtValue* v){if((v->type&0x40)&&v->iface&&v->data.ptr)((ExtRelease)0xa63b70)((void*)v->iface,v,v->data.ptr);}
static int stats_get_context(U32 ptr,U32* movie,U32* set,U32* get,char prefix[96],int pause){
 U32 vt=0,fn=0,path=0,plen=0,root=0,mvt=0;
 if(!ptr||!ext_signature(0x4d65b0,ext_root_sig)||!ext_signature(0xa63b70,ext_rel_sig))return 0;
 if(!readmem(ptr,&vt,4)||vt<0x00c00000||vt>=0x00de0000||!readmem(vt,&fn,4)||!executable_game(fn)||!readmem(ptr+8,&path,4)||!readmem(ptr+0xc,&plen,4)||!plen||!ext_text(path,prefix))return 0;
 if(pause){
  if(!ext_equal(prefix,"mc_selections.ladderStats")&&!ext_equal(prefix,"_root.mc_selections.ladderStats")&&!ext_equal(prefix,".mc_selections.ladderStats")&&!ext_equal(prefix,"_level0.mc_selections.ladderStats"))return 0;
 }else if(!ext_equal(prefix,"ladder_main.ladderStats")&&!ext_equal(prefix,"_root.ladder_main.ladderStats")&&!ext_equal(prefix,".ladder_main.ladderStats")&&!ext_equal(prefix,"_level0.ladder_main.ladderStats"))return 0;
 root=(U32)((ExtRoot)0x4d65b0)((void*)ptr);
 if(!root||!readmem(root+0x58,movie,4)||!*movie||!readmem(*movie,&mvt,4)||mvt!=0xd92ba8||!readmem(mvt+0x40,set,4)||!readmem(mvt+0x44,get,4)||*set!=0xac7810||*get!=0xab7b90||!executable_game(*set)||!executable_game(*get))return 0;
 return 1;
}
static int stats_value_ok(ExtValue* v){U32 t=v->type&0x8f;return t==3||((t==4||t==5)&&v->data.ptr&&(!(v->type&0x40)||v->iface));}
static void stats_dispatch(U32 vm,U32 ip,U32 ctx,U32 g){
 int pause=ip==g+PAUSE_STATS_LABEL_DELTA;
 U32 global_off=pause?PAUSE_STATS_GLOBAL:0x11e4,return_off=pause?PAUSE_STATS_RETURN:0x1cf0;
 if(pending_mode!=2||g<0x10000+global_off||g>0x7ff00000||(!pause&&ip!=g+STATS_LABEL_DELTA))return;
 U32 loc=0,index=0,ptr=0,next=0,code[8],end=1,base=g-global_off,fl=0,header[16];
 if(pause){
  if(!difficulty_owned||difficulty_serial!=mode_serial||!readmem(base,header,sizeof(header))||!equal((U8*)header,(const U8*)pause_stats_header,sizeof(header)))return;
 }else if(!ladder_preflight(base))return;
 if(!gameinfo_import(ctx)||!readmem(vm+0x10,&loc,4)||!loc||!readmem(loc+4,&index,4)||index!=2)return;
 if(!readmem(vm+8,&next,4)||!readmem(ip-8,code,sizeof(code))||!readmem(base+return_off,&end,4)||!readmem(0x00e39df0,&fl,4)||fl!=0){stats_refuse(1);return;}
 U32 dest=pause?pause_stats_return_target(pending_mode,g,ip,next,index,code,end,header):stats_return_target(pending_mode,g,ip,next,index,code,end);
 if(!dest||!readmem(loc,&ptr,4)){stats_refuse(2);return;}
 U32 movie=0,set=0,get=0;char prefix[96],label[128],value[128];
 if(!stats_get_context(ptr,&movie,&set,&get,prefix,pause)){stats_refuse(3);return;}
 ext_path(label,prefix,"label2","varText");ext_path(value,prefix,"stat2","varText");
 ExtValue oldlabel={0},oldvalue={0};
 int ok=((ExtGet)get)((void*)movie,&oldlabel,label)&&stats_value_ok(&oldlabel)&&((ExtGet)get)((void*)movie,&oldvalue,value)&&stats_value_ok(&oldvalue);
 if(!ok){stats_refuse(4);goto done;}
 U32 wins=cycle_serial==mode_serial?cycle_wins:0;
 if(wins>RECORD_LIMIT||(cycle_serial==mode_serial&&cycle_fault)){stats_refuse(5);goto done;}
 record_load();U32 best=record_best(record_best_wins,wins);
 char display[32];char* p=record_decimal(display,wins);p=add(p," / ");record_decimal(p,best);
 if(!ext_settext(movie,set,label,"WINS / BEST:")||!ext_settext(movie,set,value,display)){
  ((ExtSet)set)((void*)movie,label,&oldlabel,0);((ExtSet)set)((void*)movie,value,&oldvalue,0);stats_refuse(6);goto done;
 }
 /* Only the label helper is skipped, after both replacement setters report
    success. Original value and label restored if the return change fails. */
 if(!putword(vm+8,dest)){
  U32 check=0;if(!readmem(vm+8,&check,4)||check!=dest){((ExtSet)set)((void*)movie,label,&oldlabel,0);((ExtSet)set)((void*)movie,value,&oldvalue,0);stats_refuse(7);goto done;}
 }
 if(stats_last_serial!=mode_serial||stats_last_wins!=wins||stats_last_best!=best){
  stats_last_serial=mode_serial;stats_last_wins=wins;stats_last_best=best;char b[128];p=add(b,"ENDLESS_STATS_UI_APPLIED wins=");p=record_decimal(p,wins);p=add(p," best=");p=record_decimal(p,best);p=add(p,"\r\n");line(b,(U32)(p-b));
 }
 done:stats_release_value(&oldvalue);stats_release_value(&oldlabel);
}
