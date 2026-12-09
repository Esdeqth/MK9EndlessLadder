/* Experimental extension of the stock AS2 ladder clip. No movie seek, no
   GFx native detour, no resource changes. The stock setup has filled 10 rows.
   Reuse the game's own Invoke wrapper; use its observed GFx virtual ABI for
   typed properties. All calls are restricted to the exact ladder VM site. */
#define EXT_DELTA 0x5a50UL
#define EXT_PREP_DELTA 0x46d8UL
#define EXT_LOOP_OFF 0x588cUL
#define EXT_LOOP_COUNT_OFF (EXT_LOOP_OFF+20)
#define EXT_COUNT 3U
static const char* const ext_names[]={"BARAKA","CYBER SUB-ZERO","CYRAX","ERMAC","FREDDY KRUEGER","JADE","JAX","JOHNNY CAGE","KABAL","KANO","KENSHI","KITANA","KRATOS","KUNG LAO","LIU KANG","MILEENA","NIGHTWOLF","NOOB SAIBOT","QUAN CHI","RAIDEN","RAIN","REPTILE","SCORPION","SEKTOR","SHEEVA","SINDEL","SKARLET","SMOKE","SONYA","STRYKER","SUB-ZERO"};
static int ext_equal(const char* a,const char* b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int ext_portrait(const U8* id,char out[80],const char** display){
 for(U32 i=0;i<sizeof(eligible)/sizeof(eligible[0]);i++){
  const char* base=eligible[i].id;U32 n=0;while(base[n])n++;
  if(!equal(id,(const U8*)base,n))continue;
  if(id[n]&&(id[n]!='_'||id[n+2]||!((id[n+1]>='A'&&id[n+1]<='Z')||(id[n+1]>='a'&&id[n+1]<='z'))))continue;
  char* p=add(out,"#");p=add(p,base+5);p=add(p,"_ui.ladder");*p=0;*display=ext_names[i];return 1;
 }
 return 0;
}
static double ext_shift_logo(double y,double pitch){return y-3*pitch;}
#ifndef EXT_MODEL_ONLY
int _fltused=0;
/* GFxValue from engine's own SetVariable at 4d6b5a and GetVariable 4d62f7. */
typedef struct {U32 iface,type;union {double number;U32 ptr;U32 boolean;} data;} ExtValue;
typedef U8 (__thiscall *ExtSet)(void*,const char*,const ExtValue*,U32);
typedef U8 (__thiscall *ExtGet)(void*,ExtValue*,const char*);
typedef void (__thiscall *ExtRelease)(void*,ExtValue*,U32);
typedef void (__thiscall *ExtInvoke)(void*,const char*,const char*,const U32*);
typedef void* (__thiscall *ExtRoot)(void*);
static U32 ext_serial=0xffffffffUL,ext_movie=0,ext_done=0;
static U32 ext_loop_base,ext_loop_owner,ext_loop_vm;
static double ext_logo_target;
static int ext_logo_requested;
static U32 ext_depth_mask,ext_decor_shifted;
static double ext_decor_original,ext_decor_target;
static const char* const ext_clips[]={"level11","level12","level13"};
static const U8 ext_inv_sig[16]={0x55,0x8b,0xec,0x6a,0xff,0x68,0x48,0xa1,0xbf,0x00,0x64,0xa1,0,0,0,0};
static const U8 ext_root_sig[16]={0x56,0x57,0x8b,0xf9,0x8b,0x77,0x1c,0x85,0xf6,0x74,0x35,0x81,0xfe,0xef,0xbe,0xad};
static const U8 ext_rel_sig[16]={0x8b,0x44,0x24,0x04,0x8b,0x40,0x04,0x25,0x8f,0x00,0x00,0x00,0x83,0xc0,0xfc,0x83};
static int ext_signature(U32 addr,const U8* sig){U8 a[16];return executable_game(addr)&&readmem(addr,a,16)&&equal(a,sig,16);}
static int ext_text(U32 addr,char s[96]){for(U32 i=0;i<96;i++){if(!readmem(addr+i,s+i,1))return 0;if(!s[i])return 1;}return 0;}
static void ext_path(char dst[128],const char* prefix,const char* name,const char* prop){char* p=add(dst,prefix);p=add(p,".");p=add(p,name);if(prop&&*prop){p=add(p,".");p=add(p,prop);}*p=0;}
static int ext_number(U32 movie,U32 get,const char* path,double* out){
 ExtValue v={0};int ok=((ExtGet)get)((void*)movie,&v,path);int num=ok&&v.type==3;
 if(num)*out=v.data.number;
 if((v.type&0x40)&&v.iface&&v.data.ptr)((ExtRelease)0xa63b70)((void*)v.iface,&v,v.data.ptr);
 return num;
}
static int ext_setnum_mode(U32 movie,U32 set,const char* path,double n,U32 mode){ExtValue v={0};v.type=3;v.data.number=n;return ((ExtSet)set)((void*)movie,path,&v,mode)!=0;}
static int ext_setnum(U32 movie,U32 set,const char* path,double n){return ext_setnum_mode(movie,set,path,n,0);}
static int ext_setbool(U32 movie,U32 set,const char* path,int n,U32 sticky){ExtValue v={0};v.type=2;v.data.boolean=n?1:0;return ((ExtSet)set)((void*)movie,path,&v,sticky)!=0;}
static int ext_settext(U32 movie,U32 set,const char* path,const char* s){unsigned short w[80];U32 n=0;while(s[n]&&n<79){w[n]=(U8)s[n];n++;}w[n]=0;ExtValue v={0};v.type=5;v.data.ptr=(U32)w;return ((ExtSet)set)((void*)movie,path,&v,0)!=0;}
/* AS2 frame 1 declares these methods on each stock clip. Both image
   methods explicitly access this.idleHead / this.activeHead. Duplicate
   clips lack them in the captured run. Transfer the managed GFx object
   within the same movie, then release only our temporary reference. */
static int ext_copy_method(U32 movie,U32 set,U32 get,const char* src,const char* dst){
 ExtValue v={0},check={0};
 int ok=((ExtGet)get)((void*)movie,&v,src)&&v.type==0x46&&v.iface&&v.data.ptr;
 if(ok)ok=((ExtSet)set)((void*)movie,dst,&v,0)!=0;
 if(ok)ok=((ExtGet)get)((void*)movie,&check,dst)&&check.type==0x46&&check.iface&&check.data.ptr;
 if((check.type&0x40)&&check.iface&&check.data.ptr)((ExtRelease)0xa63b70)((void*)check.iface,&check,check.data.ptr);
 if((v.type&0x40)&&v.iface&&v.data.ptr)((ExtRelease)0xa63b70)((void*)v.iface,&v,v.data.ptr);
 return ok;
}
static int ext_initialize_duplicate(U32 movie,U32 set,U32 get,const char* prefix,const char* name){
 static const char* const methods[]={"SetIdleHeadImage","SetActiveHeadImage"};
 static const char* const depths[]={"activeHead._z","activeFrame._z","number._z"};
 static const double expected[]={-400,-400,-100};
 char src[128],dst[128];
 for(U32 i=0;i<2;i++){
  ext_path(src,prefix,"level10",methods[i]);ext_path(dst,prefix,name,methods[i]);
  if(!ext_copy_method(movie,set,get,src,dst))return 1+i;
 }
 for(U32 i=0;i<3;i++){
  double value=0,actual=0;ext_path(src,prefix,"level10",depths[i]);ext_path(dst,prefix,name,depths[i]);
  if(!ext_number(movie,get,src,&value)||value!=expected[i]||!ext_setnum(movie,set,dst,value)||!ext_number(movie,get,dst,&actual)||actual!=value)return 3+i;
 }
 return 0;
}
static void ext_invoke(U32 clip,const char* method,const char* fmt,const U32* args){((ExtInvoke)0x4d6690)((void*)clip,method,fmt,args);}
static void ext_remove(U32 clip,const char* name){char method[64];char* p=add(method,name);p=add(p,".removeMovieClip");*p=0;ext_invoke(clip,method,"",0);}
static void ext_log(const char* tag,U32 code){char b[128];char* p=add(b,tag);p=add(p," code=");p=hex(p,code);p=add(p,"\r\n");line(b,(U32)(p-b));}
/* Verified AS2 MovieView vtable in the shipped MKKE.exe. +5c is the
   typed Invoke(method, result, values, count), not the variadic wrapper.
   getDepth/swapDepths use AS2 depth = SWF depth - 0x4000. */
typedef U8 (__thiscall *ExtTypedInvoke)(void*,const char*,ExtValue*,const ExtValue*,U32);
static const U8 ext_typed_sig[16]={0x8b,0x44,0x24,0x10,0x8b,0x54,0x24,0x0c,0x50,0x8b,0x44,0x24,0x0c,0x52,0x8b,0x54};
static int ext_typed(U32 movie,const char* path,ExtValue* out,const ExtValue* args,U32 n){
 U32 vt=0,a[8];
 if(!readmem(movie,&vt,4)||vt!=0xd92ba8||!readmem(vt+0x40,a,sizeof(a))||a[0]!=0xac7810||a[1]!=0xab7b90||a[7]!=0xac5a90||!ext_signature(a[7],ext_typed_sig))return 0;
 return ((ExtTypedInvoke)a[7])((void*)movie,path,out,args,n)!=0;
}
static void ext_drop(ExtValue* v){if((v->type&0x40)&&v->iface&&v->data.ptr)((ExtRelease)0xa63b70)((void*)v->iface,v,v->data.ptr);}
static int ext_read_depth(U32 movie,const char* prefix,const char* name,int* d){
 char path[128];ExtValue v={0};ext_path(path,prefix,name,"getDepth");
 int ok=ext_typed(movie,path,&v,0,0)&&v.type==3&&v.data.number>=-16384&&v.data.number<100000;
 if(ok){*d=(int)v.data.number;ok=(double)*d==v.data.number;}ext_drop(&v);return ok;
}
static int ext_at_depth(U32 movie,const char* prefix,int depth,ExtValue* result){
 char path[128];char* p=add(path,prefix);p=add(p,".getInstanceAtDepth");*p=0;
 ExtValue a={0};a.type=3;a.data.number=(double)depth;return ext_typed(movie,path,result,&a,1);
}
static int ext_depth_empty(U32 movie,const char* prefix,int depth){ExtValue v={0};int ok=ext_at_depth(movie,prefix,depth,&v)&&(v.type==0||v.type==1);ext_drop(&v);return ok;}
static int ext_swap_depth(U32 movie,const char* prefix,const char* name,int from,int to){
 int d=0;if(!ext_read_depth(movie,prefix,name,&d)||d!=from||!ext_depth_empty(movie,prefix,to))return 0;
 char path[128];ext_path(path,prefix,name,"swapDepths");ExtValue a={0},v={0};a.type=3;a.data.number=(double)to;
 int invoked=ext_typed(movie,path,&v,&a,1);ext_drop(&v);(void)invoked;
 return ext_read_depth(movie,prefix,name,&d)&&d==to;
}
/* Both stock resources use SWF depths 1 (backdrop), 3 (level10),
   46 (level9). 4..6 are empty. Move only level10 and the three
   duplicates, so the upper connector never draws over the next face. */
#define EXT_D10 (-16381)
static int ext_new_depth(U32 i){return EXT_D10+2-(int)i;}
static int ext_restore_depths(U32 movie,const char* prefix){
 int d=0;U32 failed=0;
 for(U32 i=0;i<EXT_COUNT;i++)if(ext_depth_mask&(1U<<i)){
  if(ext_read_depth(movie,prefix,ext_clips[i],&d)&& (d==11000+(int)i||(d==ext_new_depth(i)&&ext_swap_depth(movie,prefix,ext_clips[i],d,11000+(int)i))))ext_depth_mask&=~(1U<<i);
  else failed++;
 }
 if(ext_depth_mask&8){if(ext_read_depth(movie,prefix,"level10",&d)&&(d==EXT_D10||(d==EXT_D10+3&&ext_swap_depth(movie,prefix,"level10",d,EXT_D10))))ext_depth_mask&=~8U;else failed++;}
 if(failed)ext_log("ENDLESS_EXT_DEPTH_RESTORE_REFUSED",ext_depth_mask);
 return !failed;
}
static int ext_order_depths(U32 movie,const char* prefix){
 int d=0;if(ext_depth_mask||!ext_read_depth(movie,prefix,"level10",&d)||d!=EXT_D10||!ext_read_depth(movie,prefix,"level9",&d)||d!=-16338)return 0;
 for(U32 i=0;i<EXT_COUNT;i++)if(!ext_read_depth(movie,prefix,ext_clips[i],&d)||d!=11000+(int)i||!ext_depth_empty(movie,prefix,EXT_D10+1+(int)i))return 0;
 ext_depth_mask|=8;if(!ext_swap_depth(movie,prefix,"level10",EXT_D10,EXT_D10+3))goto fail;
 for(int i=2;i>=0;i--){ext_depth_mask|=1U<<i;if(!ext_swap_depth(movie,prefix,ext_clips[i],11000+i,ext_new_depth((U32)i)))goto fail;}
 msg("ENDLESS_EXT_DEPTH_ORDER_VERIFIED: 13,12,11,10,9 back to front.\r\n");return 1;
fail:ext_restore_depths(movie,prefix);return 0;
}
/* The red backdrop is a separate unnamed sprite at authored depth 1,
   y=-2038, x=-216 in BOTH stock resources. Obtain that instance via
   getInstanceAtDepth and a temporary reference, never guess its name. */
static int ext_shift_decor(U32 movie,U32 set,U32 get,const char* prefix,double pitch){
 ExtValue v={0},empty={0};char alias[128],path[128];double x=0,y=0,now=0;int d=0;
 ext_path(alias,prefix,"__endlessTopDecor","");
 if(!ext_at_depth(movie,prefix,-16383,&v)||(v.type!=0x48&&v.type!=0x46)||!v.iface||!v.data.ptr){ext_drop(&v);return 0;}
 int ok=((ExtSet)set)((void*)movie,alias,&v,0)!=0;ext_drop(&v);if(!ok)return 0;
 ext_path(path,prefix,"__endlessTopDecor","_x");ok=ext_number(movie,get,path,&x)&&x==-216;
 ext_path(path,prefix,"__endlessTopDecor","_y");ok=ok&&ext_number(movie,get,path,&y)&&y==-2038&&ext_read_depth(movie,prefix,"__endlessTopDecor",&d)&&d==-16383;
 if(!ok){((ExtSet)set)((void*)movie,alias,&empty,0);return 0;}
 ext_decor_original=y;ext_decor_target=ext_shift_logo(y,pitch);ext_decor_shifted=1;
 ok=ext_setnum(movie,set,path,ext_decor_target)&&ext_number(movie,get,path,&now)&&now==ext_decor_target;
 if(ok)msg("ENDLESS_EXT_BACKDROP_SHIFT_VERIFIED\r\n");else msg("ENDLESS_EXT_BACKDROP_SHIFT_UNVERIFIED\r\n");return ok;
}
static void ext_restore_decor(U32 movie,U32 set,U32 get,const char* prefix){
 if(!ext_decor_shifted)return;char path[128],alias[128];double y=0;ExtValue empty={0};
 ext_path(path,prefix,"__endlessTopDecor","_y");if(ext_number(movie,get,path,&y)&&y==ext_decor_target)ext_setnum(movie,set,path,ext_decor_original);
 ext_path(alias,prefix,"__endlessTopDecor","");((ExtSet)set)((void*)movie,alias,&empty,0);ext_decor_shifted=0;
}
static int ext_get_context(U32 vm,U32 ctx,U32 g,U32* clip,U32* movie,U32* set,U32* get,char prefix[96]){
 U32 loc=0,ptr=0,vt=0,fn=0,path=0,plen=0,root=0,mvt=0;
 if(g<0x11e4||!visual_preflight(g-0x11e4,ctx)||!readmem(vm+0x10,&loc,4)||!loc||!readmem(loc+0x15c,&ptr,4)||!ptr)return 0;
 if(!ext_signature(0x4d6690,ext_inv_sig)||!ext_signature(0x4d65b0,ext_root_sig)||!ext_signature(0xa63b70,ext_rel_sig))return 0;
 if(!readmem(ptr,&vt,4)||vt<0x00c00000||vt>=0x00de0000||!readmem(vt,&fn,4)||!executable_game(fn)||!readmem(ptr+8,&path,4)||!readmem(ptr+0xc,&plen,4)||!plen||!ext_text(path,prefix))return 0;
 if(!ext_equal(prefix,"ladder_main.ladder")&&!ext_equal(prefix,"_root.ladder_main.ladder")&&!ext_equal(prefix,".ladder_main.ladder")&&!ext_equal(prefix,"_level0.ladder_main.ladder")){char b[160];char* q=add(b,"ENDLESS_EXT_CONTEXT_PATH: ");q=add(q,prefix);q=add(q,"\r\n");line(b,(U32)(q-b));return 0;}
 root=(U32)((ExtRoot)0x4d65b0)((void*)ptr);
 if(!root||!readmem(root+0x58,movie,4)||!*movie||!readmem(*movie,&mvt,4)||mvt<0x00c00000||mvt>=0x00de0000||!readmem(mvt+0x40,set,4)||!readmem(mvt+0x44,get,4)||!executable_game(*set)||!executable_game(*get))return 0;
 *clip=ptr;return 1;
}
static void ext_logo_path(char dst[128],const char* prefix,const char* prop){char* p=dst;U32 n=0;while(prefix[n])n++;for(U32 i=0;i<n-7;i++)*p++=prefix[i];p=add(p,".MK_Logo.");p=add(p,prop);*p=0;}
/* The two exact stock portrait-call preparation sites provide a read-only
   sample of the actual string if it is in the local or pointed to by it. */
/* The source is sprite 130/119, frame 186, MK_Logo y=-360 px.
   The ladder's scale at this point is ~1, and its stock row pitch is 217.
   Move the logo by three pitches in its own parent space, never seek. */
static int ext_loop_signature(U32 base,U32 count){
 U32 a[6];const U32 expected[4]={0x10,0x02020003,0x22c,0x160};
 return ladder_preflight(base)&&readmem(base+EXT_LOOP_OFF,a,sizeof(a))&&executable_game(a[0])&&equal((U8*)(a+1),(const U8*)expected,sizeof(expected))&&a[5]==count;
}
static void ext_end_loop(U32 vm,U32 base){
 if(!ext_loop_base)return;
 if(vm!=ext_loop_vm||base!=ext_loop_base)return;
 MBI m;int same=VirtualQuery((void*)(base+EXT_LOOP_COUNT_OFF),&m,sizeof(m))==sizeof(m)&&m.allocation==ext_loop_owner;
 if(same&&ext_loop_signature(base,13)&&putword(base+EXT_LOOP_COUNT_OFF,10)){
  ext_loop_base=ext_loop_vm=ext_loop_owner=0;visual_intro_rows=0;msg("ENDLESS_EXT_STOCK_FILL_DONE: loop bound restored to 10.\r\n");
 }else if(same&&ext_loop_signature(base,10)){
  ext_loop_base=ext_loop_vm=ext_loop_owner=0;visual_intro_rows=0;msg("ENDLESS_EXT_STOCK_FILL_DONE: original bound already present.\r\n");
 }else msg("ENDLESS_EXT_LOOP_RESTORE_REFUSED: close game if UI misbehaves.\r\n");
}
static void ext_cleanup(U32 clip,U32 movie,U32 set,U32 get,const char* prefix){
 if(!ext_done)return;
 if(movie==ext_movie){
  char path[128];U32 removed=0;
  ext_restore_decor(movie,set,get,prefix);
  if(ext_depth_mask&&!ext_restore_depths(movie,prefix)){msg("ENDLESS_EXT_CLEANUP_DEFERRED: depth restore not verified.\r\n");return;}
  for(U32 i=0;i<EXT_COUNT;i++){double old;ext_path(path,prefix,ext_clips[i],"_y");if(!(ext_depth_mask&(1U<<i))&&ext_number(movie,get,path,&old)){ext_remove(clip,ext_clips[i]);removed++;}}
  /* Restore only an actually shifted surviving logo, never change the
     coordinate of a different (new timeline) instance. */
  double old=0;ext_logo_path(path,prefix,"_y");
  if(ext_logo_requested&&ext_number(movie,get,path,&old)&&old>ext_logo_target-1&&old<ext_logo_target+1)ext_setnum_mode(movie,set,path,-360,0);
  ext_log("ENDLESS_EXT_CLEANUP",removed);
 }
 ext_movie=ext_done=0;ext_logo_requested=0;ext_depth_mask=0;ext_decor_shifted=0;
}
static void ext_prepare(U32 vm,U32 ip,U32 ctx,U32 g){
 const U32 sig[5]={0x459910,0,0x02040002,0x22c,0xc};U32 c[5],locals=0,index=0;
 if(ip-g!=EXT_PREP_DELTA||!readmem(ip-8,c,sizeof(c))||!equal((U8*)c,(const U8*)sig,sizeof(c))||!readmem(vm+0x10,&locals,4)||!locals||!readmem(locals+0x160,&index,4)||index)return;
 U32 wins=cycle_serial==mode_serial?cycle_wins:0;
 int start=visual_enabled()&&!wins&&ext_serial!=mode_serial;
 int cleanup=ext_done&&(!visual_enabled()||wins||ext_serial!=mode_serial);
 if(!start&&!cleanup)return;
 U32 clip=0,movie=0,set=0,get=0;char prefix[96],path[128];
 if(!ext_get_context(vm,ctx,g,&clip,&movie,&set,&get,prefix)){if(start){ext_serial=mode_serial;ext_log("ENDLESS_EXT_REFUSED_CONTEXT",2);}return;}
 if(cleanup){ext_cleanup(clip,movie,set,get,prefix);if(ext_done)return;}
 if(!start)return;
 ext_serial=mode_serial;
 if(ext_loop_base){msg("ENDLESS_EXT_REFUSED: previous loop still owned.\r\n");return;}
 U32 base=g-0x11e4;MBI m;
 if(!ext_loop_signature(base,10)||VirtualQuery((void*)(base+EXT_LOOP_COUNT_OFF),&m,sizeof(m))!=sizeof(m)||!menu_range(base+EXT_LOOP_COUNT_OFF,4,m.allocation)){ext_log("ENDLESS_EXT_REFUSED_LOOP",1);return;}
 if(!visual_extend_initial()){ext_log("ENDLESS_EXT_REFUSED_PLAN",1);return;}
 double y10=0,y9=0,x=0,sx=0,sy=0;
 ext_path(path,prefix,"level10","_y");if(!ext_number(movie,get,path,&y10)){ext_log("ENDLESS_EXT_REFUSED_LAYOUT",3);return;}
 ext_path(path,prefix,"level9","_y");if(!ext_number(movie,get,path,&y9)){ext_log("ENDLESS_EXT_REFUSED_LAYOUT",4);return;}
 ext_path(path,prefix,"level10","_x");if(!ext_number(movie,get,path,&x)||!(y9-y10>180&&y9-y10<260)||!(x>-100&&x<100)){ext_log("ENDLESS_EXT_REFUSED_LAYOUT",5);return;}
 ext_path(path,prefix,"level10","_xscale");if(!ext_number(movie,get,path,&sx)||!(sx>50&&sx<200)){ext_log("ENDLESS_EXT_REFUSED_LAYOUT",6);return;}
 ext_path(path,prefix,"level10","_yscale");if(!ext_number(movie,get,path,&sy)||!(sy>50&&sy<200)){ext_log("ENDLESS_EXT_REFUSED_LAYOUT",7);return;}
 U32 made=0,reason=0;
 for(U32 i=0;i<EXT_COUNT;i++){
  const char* name=ext_clips[i];double actual=0;
  ext_path(path,prefix,name,"_y");if(ext_number(movie,get,path,&actual)){reason=10+i;goto rollback;}
  U32 args[2]={(U32)name,11000+i};ext_invoke(clip,"level10.duplicateMovieClip","%s%d",args);made=i+1;
  double y=y10-(y9-y10)*(i+1);ext_path(path,prefix,name,"_y");if(!ext_setnum(movie,set,path,y)||!ext_number(movie,get,path,&actual)||actual<y-1||actual>y+1){reason=20+i;goto rollback;}
  ext_path(path,prefix,name,"_x");if(!ext_setnum(movie,set,path,x)){reason=30+i;goto rollback;}
  /* Only repair parent scale if needed. Child Z is initialized below. */
  ext_path(path,prefix,name,"_xscale");if(!ext_number(movie,get,path,&actual)){reason=40+i;goto rollback;}if((actual<sx-1||actual>sx+1)&&!ext_setnum(movie,set,path,sx)){reason=43+i;goto rollback;}
  ext_path(path,prefix,name,"_yscale");if(!ext_number(movie,get,path,&actual)){reason=46+i;goto rollback;}if((actual<sy-1||actual>sy+1)&&!ext_setnum(movie,set,path,sy)){reason=49+i;goto rollback;}
  /* Stock loop will localize the name, calculate the number, and invoke
     the stock active/idle image methods; no guessed img:// URLs. */
  char method[64];char* p=add(method,name);p=add(p,".gotoAndStop");*p=0;U32 inactive=(U32)"Inactive";ext_invoke(clip,method,"%s",&inactive);
  U32 init=ext_initialize_duplicate(movie,set,get,prefix,name);
  if(init){reason=100+i*10+init;goto rollback;}
  ext_log("ENDLESS_EXT_CARD_INIT_VERIFIED",11+i);
  char b[128];p=add(b,"ENDLESS_EXT_STOCK_CARD_PLANNED: ");p=add(p,name);p=add(p," fighter=");p=add(p,(const char*)visual_next[3+i]);p=add(p,"\r\n");line(b,(U32)(p-b));
 }
 /* Current row zero has already passed the first stock comparison.
    Extend the UI-only comparison for the remaining rows of this call. */
 if(!ext_loop_signature(base,10)){reason=60;goto rollback;}
 if(!putword(base+EXT_LOOP_COUNT_OFF,13)){
  if(ext_loop_signature(base,13)&&!putword(base+EXT_LOOP_COUNT_OFF,10)){msg("ENDLESS_EXT_LOOP_WRITE_UNCERTAIN: close game.\r\n");visual_intro_rows=13;ext_loop_base=base;ext_loop_owner=m.allocation;ext_loop_vm=vm;ext_movie=movie;ext_done=1;return;}
  reason=61;goto rollback;
 }
 ext_loop_base=base;ext_loop_owner=m.allocation;ext_loop_vm=vm;visual_intro_rows=13;ext_movie=movie;ext_done=1;
 msg("ENDLESS_EXT_STOCK_FILL_ARMED: 13 rows; gameplay unchanged.\r\n");
 return;
rollback:
 for(U32 i=0;i<made;i++)ext_remove(clip,ext_clips[i]);ext_log("ENDLESS_EXT_ABORT_REASON",reason);
}
static void ext_intro(U32 vm,U32 ip,U32 ctx,U32 g){
 const U32 sig[5]={0x459910,0,0x02560002,0x22c,0x80000001};U32 c[5];
 if(ip-g!=EXT_DELTA||!readmem(ip-8,c,sizeof(c))||!equal((U8*)c,(const U8*)sig,sizeof(c)))return;
 if(!ext_loop_base||ext_loop_base!=g-0x11e4||ext_loop_vm!=vm)return;
 ext_end_loop(vm,g-0x11e4);
 if(ext_loop_base||!visual_enabled()||ext_serial!=mode_serial)return;
 U32 clip=0,movie=0,set=0,get=0;char prefix[96],path[128];double y10=0,y9=0,logo=-360;
 if(!ext_get_context(vm,ctx,g,&clip,&movie,&set,&get,prefix)||movie!=ext_movie){msg("ENDLESS_EXT_LOGO_SHIFT_REFUSED: movie mismatch.\r\n");return;}
 ext_path(path,prefix,"level10","_y");if(!ext_number(movie,get,path,&y10))return;
 ext_path(path,prefix,"level9","_y");if(!ext_number(movie,get,path,&y9)||!(y9-y10>180&&y9-y10<260))return;
 if(!ext_order_depths(movie,prefix))msg("ENDLESS_EXT_DEPTH_ORDER_REFUSED: preserved stock layout or attempted restore.\r\n");
 if(!ext_shift_decor(movie,set,get,prefix,y9-y10))msg("ENDLESS_EXT_BACKDROP_SHIFT_REFUSED_OR_UNVERIFIED\r\n");
 ext_logo_path(path,prefix,"_y");int present=ext_number(movie,get,path,&logo);if(!present)logo=-360;
 ext_logo_target=ext_shift_logo(logo,y9-y10);
 /* Sticky, not permanent: do not affect a later stock movie instance. */
 ext_logo_requested=1;int ok=ext_setnum_mode(movie,set,path,ext_logo_target,1);
 double actual=0;
 if(ok&&ext_number(movie,get,path,&actual)&&actual>ext_logo_target-1&&actual<ext_logo_target+1)msg("ENDLESS_EXT_LOGO_SHIFT_VERIFIED\r\n");
 else msg("ENDLESS_EXT_LOGO_SHIFT_REQUESTED: frame 186 may not exist yet; check visually.\r\n");
}
#endif
