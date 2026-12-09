#ifndef RESULTS_SCREEN_GATE_H
#define RESULTS_SCREEN_GATE_H
#define RESULT_ENTRY_OFF 0x1e00cUL
#define RESULT_POST_OFF 0x1e164UL
#define RESULT_END_OFF 0x1f960UL
#define RESULT_UI_OFF 0x1f4dcUL
#define RESULT_PROMPT_OFF 0x1f578UL
#define RESULT_UI_DELTA 0x1bc00UL
#define RESULT_FRAME_BYTES 0x130UL
static int result_screen_gate(const U32* fn,const U32* start,const U32* post,U32 end,U32 base){
 static const U32 s[10]={0x458a00,4,0x0f060002,4,0,0x459c30,4,0x0f060002,4,0x13};
 static const U32 p[12]={0x4596d0,0x15,0x0f120001,0x8b82e0,0x458ac0,0,0x0f120001,0x6c,0x4596d0,0x14,0x0f120004,0x8e1b10};
 if(base<0x10000||base>0x7ffc0000||fn[1]!=0xc6f09647UL||fn[2]!=base+RESULT_ENTRY_OFF||fn[3]!=0x1958||fn[5]!=0x80||fn[6]!=1||fn[7]!=0||fn[8]!=0x4b||fn[10]!=0x14||end)return 0;
 for(U32 i=0;i<10;i++)if(start[i]!=s[i])return 0;
 for(U32 i=0;i<12;i++)if(post[i]!=p[i])return 0;
 return 1;
}
static int result_ui_gate(const U32* code,U32 next,U32 base,const U32* prompt){
 return code[0]==0x459910&&code[1]==0&&code[2]==0x0f680002&&code[3]==0x6c&&code[4]==0x58&&next==base+RESULT_UI_OFF+20&&prompt[0]==0x4596d0&&prompt[1]==0x15&&prompt[2]==0x0f6e0004&&prompt[5]==prompt[6]&&prompt[5]!=0;
}
/* Original gamelogic call at file 0x6cf0: fade_from_black(1, .03f, 0).
   Native OP_03F resolves import #10 and takes three literal arguments. */
#define RESULT_FADE_CALL_OFF 0x6cf0UL
#define RESULT_FADE_STACK_RESERVE 0x300UL
static int result_fade_gate(const U32* call,const U32* import){
 static const U32 expected[7]={0x45d520,0x15,0x014f0004,0x8000000a,1,0x3cf5c290,0};
 for(U32 i=0;i<7;i++)if(call[i]!=expected[i])return 0;
 return import[0]==0xf1cf379eUL&&import[2]==0x70b69553UL;
}
#endif
