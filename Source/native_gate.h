#ifndef NATIVE_GATE_H
#define NATIVE_GATE_H
static int native_gate(const U8 p[16]){
 const U8 original[16]={0xa1,0xf4,0x9d,0xe3,0x00,0x8b,0x40,0x3c,0x0f,0xb7,0x08,0x8b,0x50,0x04,0x56,0x8b};
 for(int i=0;i<16;i++)if(p[i]!=original[i])return 0;
 return 1;
}
static void make_native_patch(U8 p[8],U32 site,U32 dest){
 U32 rel=dest-site-5;
 p[0]=0xe9;for(int i=0;i<4;i++)p[1+i]=(U8)(rel>>(8*i));p[5]=0x8b;p[6]=0x40;p[7]=0x3c;
}
#endif
