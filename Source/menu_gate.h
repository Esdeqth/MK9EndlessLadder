#ifndef MENU_GATE_H
#define MENU_GATE_H
static int menu_code_gate(const U32 c[29], U32 t, int patched, U32 open_hook,const U32 replacement[4]){
 (void)open_hook;
 const U32 expected[29]={0x459910,0,0x031e0002,0,0x400003a4,0x4589d0,4,0x031e0002,0,0xe,0x459910,0,0x031e0002,0,0x40000044,0x4589d0,4,0x031e0002,0,6,0x45c280,0x15,0x031e0005,8,0,6,0,0,0};
 for(int i=0;i<29;i++){
  U32 v=expected[i]; if(i==24)v=t; if(i==26)v=t-0x360;
  int k=i==24?2:i==25?3:-1;
  if(k>=0&&patched==2){if(c[i]!=v&&c[i]!=replacement[k])return 0;continue;}
  if(k>=0&&patched==1)v=replacement[k];
  if(c[i]!=v)return 0;
 }
 return 1;
}
#endif
