#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint32_t U32;
#include "results_call_gate.h"
int main(void){
 U32 b=0x1e280000,fn[12]={0,0xd6be1c3d,b+0x1ad10,20,0,4,0,0,0x41,0,0,0},code[5]={0x458ae0,1,0x0d550001,250,0};
 unsigned n=0;assert(result_constant_gate(fn,code,b));n++;
 int keys[]={1,2,3,5,6,7,8,10};for(unsigned i=0;i<sizeof(keys)/sizeof(*keys);i++){fn[keys[i]]^=1;assert(!result_constant_gate(fn,code,b));fn[keys[i]]^=1;n++;}
 for(int i=0;i<5;i++){code[i]^=1;assert(!result_constant_gate(fn,code,b));code[i]^=1;n++;}
 assert(!result_constant_gate(fn,code,b+4));n++;
 for(U32 cap=64;cap<1024;cap++)for(U32 used=0;used<cap+20;used++){
  U32 lo=0x100000,top=lo+used;int expected=(used+20<cap);assert(!!result_stack_gate(lo,lo,top,lo,cap,20)==expected);n++;
 }
 assert(!result_stack_gate(0x10000,0x10010,0x10008,0x10010,100,20));n++;
 printf("%u guard checks passed\n",n);return 0;
}
