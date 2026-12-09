#ifndef DIFFICULTY_GATE_H
#define DIFFICULTY_GATE_H
#define DIFFICULTY_ADDR 0x00e89d10UL
#define GAMEINFO_ADDR 0x00e89b70UL
/* PlayerSelect file +2bacc: CheckForStart calls HasSelectedDifficulty.
   OP05 copies VM+1c; OP52 negates; OP06 writes VM+1c; OP3c branches if 0.
   Return 1 from this one call only, after the original ready check. */
static U32 endless_level(U32 wins){return wins>=20?4:wins/5;}
static int difficulty_gate(U32 mode,U32 gameinfo,U32 value,const U32 h[16],const U32 c[20]){
 static const U32 header[16]={1,0x638a9464,0xd2,0x36,0x11,4,0,0x25,0x1b08,0,0x5d92c,0x41d0,0x3d40,0x474,0x1b08,0};
 static const U32 alternate[16]={1,0x638a9464,0xd2,0x36,0x11,4,0,0x25,0x1c70,0,0x5d92c,0x4202,0x3ea8,0x477,0x1c70,0};
 static const U32 expected[20]={0x45c280,0x15,0x0b190001,0x23,0x458ac0,0,0x0b190001,0x4c,0x4598b0,0,0x0b190002,0x4c,0x4c,0x458ae0,0,0x0b190001,0x4c,0x459690,1,0x0b190001};
 if(mode!=2||gameinfo!=GAMEINFO_ADDR||value>4)return 0;
 int a=1,b=1;for(int i=0;i<16;i++){if(h[i]!=header[i])a=0;if(h[i]!=alternate[i])b=0;}
 if(!a&&!b)return 0;
 for(int i=0;i<20;i++)if(c[i]!=expected[i])return 0;
 return a?1:2;
}
#endif
