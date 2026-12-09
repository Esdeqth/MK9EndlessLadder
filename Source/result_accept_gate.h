#ifndef RESULT_ACCEPT_GATE_H
#define RESULT_ACCEPT_GATE_H
#define RESULT_WAIT_OFF 0x1f79cUL
#define RESULT_CLEANUP_OFF 0x1f7e0UL
/* Exact stock OP_006 / conditional branch / sleep and loop back. Only
   the OP_006 handler pointer is replaced in the live result script. */
static int result_accept_gate(const U32* words,U32 handler){
 return words[0]==handler&&words[1]==0&&words[2]==0x0f800001&&words[3]==0x6c&&
 words[4]==0x459690&&words[5]==1&&words[6]==0x0f800001&&words[7]==9;
}
/* No activation from a button held on entry. Each source must be observed
   released while the game is foreground before a fresh press is accepted. */
static int result_accept_edge(U32* armed,U32 available,U32 down,int foreground){
 if(!foreground){*armed=0;return 0;}
 *armed&=available;
 U32 hit=*armed&down&available;
 *armed|=available&~down;
 *armed&=~down;
 return hit!=0;
}
#endif
