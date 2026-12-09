#ifndef POPUP_GATE_H
#define POPUP_GATE_H
/* PlayerSelect initialization: the original branch at site+0x100 can jump
   to the stats-popup predicate at site+0x1e0. Skip only the difficulty
   presentation block, without changing its code or any GFx assets. */
static U32 popup_target(U32 mode,U32 variant,U32 g,U32 ip,U32 next,
 const U32 first[8],const U32 branch[4],const U32 end[4],const U32 dest[8]){
 static const U32 a[8]={0x45c280,0x15,0x024a0001,0x21,0x458ac0,0,0x024a0001,0x5c};
 static const U32 b[4]={0x459690,1,0x024a0001,0x34};
 static const U32 e[4]={0x4596b0,1,0x024a0001,0xb4};
 static const U32 d[8]={0x45c280,0x15,0x02510001,0x22,0x458ac0,0,0x02510001,0x5c};
 if(mode!=2||(variant!=1&&variant!=2)||g<0x176c8||g>0x7ff00000)return 0;
 if(ip!=g+(variant==1?0xab68:0xacd0)||next!=ip+8)return 0;
 for(int i=0;i<8;i++)if(first[i]!=a[i]||dest[i]!=d[i])return 0;
 for(int i=0;i<4;i++)if(branch[i]!=b[i]||end[i]!=e[i])return 0;
 return ip-8+0x1e0;
}
#endif
