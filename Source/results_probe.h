/* Validate the live cross-script context before invoking the results screen. */
static void result_probe(U32 vm,U32 ctx,U32 g){
 U32 imports=0,desc=0,d[7],dest=0,did=0,globals=0,functions=0,entry=0,fn[12],exec=0,header[16];
 const U32 expected[16]={1,0x638a9464,0x6b,0x17,0x29,4,4,0x12,0x130,1,0x26af0,0x1984,0x1380,0x117,0x124,0xc};
 U32 wins=cycle_serial==mode_serial?cycle_wins:0;
 char b[192],*p=add(b,"ENDLESS_RESULTS_PROBE wins=");p=hex(p,wins);p=add(p," best=");p=hex(p,record_best_wins);p=add(p," vm=");p=hex(p,vm);p=add(p," ladder_ctx=");p=hex(p,ctx);p=add(p,"\r\n");line(b,(U32)(p-b));
 if(!readmem(ctx+0x94,&imports,4)||!imports){msg("RESULTS_PROBE_REFUSED: no import table.\r\n");return;}
 /* The OP_03F index is 1-based. Discover the known descriptor, rather
    than assuming the slot number from one static call site. */
 for(U32 i=0;i<0x1d;i++){
  U32 a=0,first=0;
  if(!readmem(imports+i*4,&a,4)||!a||!readmem(a,&first,4)||first!=0x1ea00944)continue;
  if(!readmem(a,d,sizeof(d))||d[2]!=0x685f5457)continue;
  if(desc){msg("RESULTS_PROBE_REFUSED: ambiguous ExecuteFight descriptor.\r\n");return;}
  desc=a;exec=i+1;
 }
 if(!desc||!readmem(desc,d,sizeof(d))){msg("RESULTS_PROBE_REFUSED: ExecuteFight import not found.\r\n");return;}
 p=add(b,"RESULTS_EXECUTE_FIGHT_IMPORT index=");p=hex(p,exec);p=add(p,"\r\n");line(b,(U32)(p-b));
 dest=d[4];if(!dest||dest==0xdeadbeef||d[5]==0xffffffffUL||!readmem(dest+4,&did,4)||did!=d[5]){msg("RESULTS_PROBE_REFUSED: no live cached gamelogic context.\r\n");return;}
 if(!readmem(dest+0x84,&globals,4)||globals<0x138e4||globals>0x7ff00000||!readmem(globals-0x38e4,header,sizeof(header))||!equal((U8*)header,(const U8*)expected,sizeof(header))){msg("RESULTS_PROBE_REFUSED: gamelogic header mismatch.\r\n");return;}
 if(!readmem(dest+0x8c,&functions,4)||!functions||!readmem(functions+4*(0x4b-1),&entry,4)||!entry||!readmem(entry,fn,sizeof(fn))){msg("RESULTS_PROBE_REFUSED: result function descriptor unreadable.\r\n");return;}
 U32 base=globals-0x38e4,code=base+0x1e00c;
 if(fn[2]!=code){msg("RESULTS_PROBE_REFUSED: result entry pointer mismatch.\r\n");return;}
 msg("RESULTS_PROBE_READY: live function entry validated.\r\n");
 result_try_call(vm,ctx,dest,base,functions);
}
