#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint32_t U32;typedef unsigned char U8;
static U32 mode_serial;
static int old_exists,new_exists,rename_ok,moves;
static char* add(char* p,const char* s){while(*s)*p++=*s++;return p;}
static int equal(const U8*a,const U8*b,U32 n){return !memcmp(a,b,n);}
#define msg(s) ((void)0)
#define line(b,n) ((void)0)
static U32 GetModuleFileNameA(void*h,char*p,U32 n){(void)h;(void)n;strcpy(p,"C:\\MK9\\MKKE.exe");return strlen(p);}
static U32 GetFileAttributesA(const char*p){if(strstr(p,"Test7"))return old_exists?0:0xffffffffu;return new_exists?0:0xffffffffu;}
static int MoveFileA(const char*a,const char*b){assert(strstr(a,"Test7"));assert(strstr(b,"MK9EndlessRecords.ini"));moves++;if(!rename_ok||!old_exists||new_exists)return 0;old_exists=0;new_exists=1;return 1;}
static U32 GetPrivateProfileStringA(const char*a,const char*b,const char*c,char*d,U32 n,const char*p){(void)a;(void)b;(void)c;(void)n;if(GetFileAttributesA(p)==0xffffffffu){*d=0;return 0;}strcpy(d,"42");return 2;}
static int WritePrivateProfileStringA(const char*a,const char*b,const char*c,const char*d){(void)a;(void)b;(void)c;(void)d;return 1;}
#include "record_runtime.h"
static void run(int old,int new,int move,int expected_moves,int legacy,U32 best){
 old_exists=old;new_exists=new;rename_ok=move;moves=0;record_path[0]=0;record_loaded=0;record_best_wins=0;record_load();
 assert(record_loaded&&record_best_wins==best&&moves==expected_moves);
 assert(!strcmp(record_path,legacy?"C:\\MK9\\MK9EndlessTest7Records.ini":"C:\\MK9\\MK9EndlessRecords.ini"));
 if(old&&!new&&move)assert(!old_exists&&new_exists);
 if(new)assert(new_exists&&old_exists==old);
 assert(record_get_path()&&moves==expected_moves);
}
int main(void){run(0,0,1,0,0,0);run(1,0,1,1,0,42);run(1,0,0,1,1,42);run(1,1,1,0,0,42);run(0,1,1,0,0,42);puts("Record rename: new install, migration, failure fallback, existing destination passed.");}
