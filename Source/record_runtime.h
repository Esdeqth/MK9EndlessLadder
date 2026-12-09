/* Separate INI next to MKKE.exe. No edits to game saves or localization. */
#include "record_model.h"
static char record_path[260];
static U32 record_loaded,record_best_wins,record_dirty;
static U32 record_start_serial=0xffffffffUL,record_start_best;
static int record_get_path(void){
 if(record_path[0])return 1;
 char path[260];U32 n=GetModuleFileNameA(0,path,sizeof(path));
 if(!n||n>=sizeof(path))return 0;
 while(n&&path[n-1]!='\\'&&path[n-1]!='/')n--;
 static const char name[]="MK9EndlessRecords.ini",legacy[]="MK9EndlessTest7Records.ini";
 if(!n||n+sizeof(legacy)>sizeof(record_path))return 0;
 for(U32 i=0;i<n;i++)record_path[i]=path[i];add(record_path+n,name)[0]=0;
 /* Migrate once, without overwriting an existing new file. If renaming
    fails, keep using the old file instead of silently resetting the record. */
 if(GetFileAttributesA(record_path)==0xffffffffUL){
  add(path+n,legacy)[0]=0;
  U32 attr=GetFileAttributesA(path);
  if(attr!=0xffffffffUL&&!(attr&0x10)&&!MoveFileA(path,record_path)&&GetFileAttributesA(record_path)==0xffffffffUL)add(record_path,path)[0]=0;
 }
 return 1;
}
static int record_read(const char* key,U32* result){
 char v[32];if(!record_get_path())return 0;
 U32 n=GetPrivateProfileStringA("EndlessLadder",key,"",v,sizeof(v),record_path);
 return n&&n<sizeof(v)-1&&record_parse(v,result);
}
static void record_load(void){
 if(record_loaded)return;
 if(!record_get_path()){msg("ENDLESS_RECORD_PATH_FAILED\r\n");return;}
 U32 n=0;record_read("BestWins",&n);record_best_wins=n;record_loaded=1;
 char b[96];char* p=add(b,"ENDLESS_RECORD_LOADED best=");p=record_decimal(p,n);p=add(p,"\r\n");line(b,(U32)(p-b));
}
static int record_write(const char* key,U32 value){
 char v[16];record_decimal(v,value);U32 actual=0;
 return record_get_path()&&WritePrivateProfileStringA("EndlessLadder",key,v,record_path)&&record_read(key,&actual)&&actual==value;
}
static void record_update(U32 wins){
 if(wins>RECORD_LIMIT)return;
 record_load();if(!record_loaded)return;
 if(record_start_serial!=mode_serial){record_start_serial=mode_serial;record_start_best=record_best_wins;}
 U32 best=record_best(record_best_wins,wins);
 if(best!=record_best_wins){record_best_wins=best;record_dirty=1;}
 if(record_dirty){
  if(record_write("BestWins",record_best_wins)){record_dirty=0;char b[96];char* p=add(b,"ENDLESS_RECORD_SAVED best=");p=record_decimal(p,record_best_wins);p=add(p,"\r\n");line(b,(U32)(p-b));}
  else msg("ENDLESS_RECORD_SAVE_FAILED: in-memory best retained.\r\n");
 }
}
static void record_finish(U32 wins){
 if(!record_result_valid(wins,wins+1))return;
 record_update(wins);
 if(!record_loaded)return;
 /* Store both result fields as one entry so they cannot disagree. */
 char v[32],check[32];char* p=record_decimal(v,wins);*p++=',';record_decimal(p,wins+1);
 U32 n=0;int ok=WritePrivateProfileStringA("EndlessLadder","LastResult",v,record_path);
 if(ok)n=GetPrivateProfileStringA("EndlessLadder","LastResult","",check,sizeof(check),record_path);
 U32 len=0;while(v[len])len++;
 if(ok&&n==len&&equal((U8*)v,(U8*)check,len+1)){char b[128];p=add(b,"ENDLESS_LAST_RESULT_SAVED wins=");p=record_decimal(p,wins);p=add(p," defeated_on=");p=record_decimal(p,wins+1);p=add(p,"\r\n");line(b,(U32)(p-b));}
 else msg("ENDLESS_LAST_RESULT_SAVE_FAILED\r\n");
}
