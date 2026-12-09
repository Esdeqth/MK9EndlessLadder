#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t U32;
#include "results_call_gate.h"
#include "results_screen_gate.h"
int main(void){
 U32 b=0x1d11db90,fn[12]={0,0xc6f09647,b+RESULT_ENTRY_OFF,0x1958,0,0x80,1,0,0x4b,0,0x14,0};
 U32 s[10]={0x458a00,4,0x0f060002,4,0,0x459c30,4,0x0f060002,4,0x13};
 U32 p[12]={0x4596d0,0x15,0x0f120001,0x8b82e0,0x458ac0,0,0x0f120001,0x6c,0x4596d0,0x14,0x0f120004,0x8e1b10};
 U32 u[5]={0x459910,0,0x0f680002,0x6c,0x58},q[7]={0x4596d0,0x15,0x0f6e0004,0x8b0000,0x1729,0x1885,0x1885};
 unsigned n=0;assert(result_screen_gate(fn,s,p,0,b));n++;
 int keys[]={1,2,3,5,6,7,8,10};for(unsigned i=0;i<sizeof(keys)/sizeof(*keys);i++){fn[keys[i]]^=1;assert(!result_screen_gate(fn,s,p,0,b));fn[keys[i]]^=1;n++;}
 for(int i=0;i<10;i++){s[i]^=1;assert(!result_screen_gate(fn,s,p,0,b));s[i]^=1;n++;}
 for(int i=0;i<12;i++){p[i]^=1;assert(!result_screen_gate(fn,s,p,0,b));p[i]^=1;n++;}
 assert(!result_screen_gate(fn,s,p,1,b));n++;assert(!result_screen_gate(fn,s,p,0,b+4));n++;
 assert(result_ui_gate(u,b+RESULT_UI_OFF+20,b,q));n++;
 for(int i=0;i<5;i++){u[i]^=1;assert(!result_ui_gate(u,b+RESULT_UI_OFF+20,b,q));u[i]^=1;n++;}
 for(int i=0;i<7;i++){if(i==3||i==4)continue;q[i]^=1;assert(!result_ui_gate(u,b+RESULT_UI_OFF+20,b,q));q[i]^=1;n++;}
 assert(!result_ui_gate(u,b+RESULT_UI_OFF+24,b,q));n++;
 assert(RESULT_POST_OFF>RESULT_ENTRY_OFF&&RESULT_POST_OFF<RESULT_UI_OFF&&RESULT_PROMPT_OFF>RESULT_UI_OFF&&RESULT_END_OFF>RESULT_PROMPT_OFF);
 assert(RESULT_FRAME_BYTES==0x80+0x14*8+0x10);n+=2;
 for(U32 cap=64;cap<1024;cap++)for(U32 used=0;used<cap+20;used++){
  U32 lo=0x100000,top=lo+used;assert(!!result_stack_gate(lo,lo,top,lo,cap,RESULT_FRAME_BYTES)==(used+RESULT_FRAME_BYTES<cap));n++;
 }
 U32 fade[7]={0x45d520,0x15,0x014f0004,0x8000000a,1,0x3cf5c290,0};
 U32 imp[7]={0xf1cf379e,0x41,0x70b69553,0x455d04,0,0xffffffff,0};
 assert(result_fade_gate(fade,imp));n++;
 for(int i=0;i<7;i++){fade[i]^=1;assert(!result_fade_gate(fade,imp));fade[i]^=1;n++;}
 imp[0]^=1;assert(!result_fade_gate(fade,imp));imp[0]^=1;n++;
 imp[2]^=1;assert(!result_fade_gate(fade,imp));imp[2]^=1;n++;
 printf("%u results-screen guard checks passed\n",n);return 0;
}
