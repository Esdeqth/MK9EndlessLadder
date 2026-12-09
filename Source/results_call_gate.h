#ifndef RESULTS_CALL_GATE_H
#define RESULTS_CALL_GATE_H
/* No rewards: only the stock constant-return function, not the results function. */
static int result_constant_gate(const U32* fn,const U32* code,U32 base){
 return base>=0x10000&&base<0x7ffc0000&&fn[1]==0xd6be1c3dUL&&fn[2]==base+0x1ad10&&fn[3]==20&&fn[5]==4&&fn[6]==0&&fn[7]==0&&fn[8]==0x41&&fn[10]==0&&code[0]==0x458ae0&&code[1]==1&&code[2]==0x0d550001&&code[3]==250&&code[4]==0;
}
static int result_stack_gate(U32 bottom,U32 local,U32 top,U32 scratch,U32 limit,U32 bytes){
 return bottom>=0x10000&&bottom<=local&&local<=scratch&&scratch<=top&&top<0x7fff0000&&limit>=64&&limit<=0x1000000&&top-bottom<=limit&&bytes<=limit-(top-bottom)&&top-bottom+bytes<limit;
}
#endif
