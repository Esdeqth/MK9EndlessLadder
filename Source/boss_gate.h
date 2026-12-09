#ifndef BOSS_GATE_H
#define BOSS_GATE_H
/* 0 normal, 1 Shang Tsung, 2 Goro/Kintaro, 3 Shao Kahn. */
static U32 boss_kind(U32 fight){if(!fight||fight%10)return 0;U32 r=fight%30;return r==10?1:r==20?2:3;}
static U32 boss_slot(U32 kind){return kind?kind+6:0;}
static int field_matches(const U8* field,const char* text){U32 i=0;for(;i<64&&text[i];i++)if(folded(field[i])!=folded((U8)text[i]))return 0;return i<64&&!field[i];}
static int valid_stage(const U8* p){const char* pref="BGND_";for(U32 i=0;i<5;i++)if(folded(p[i])!=(U8)pref[i])return 0;for(U32 i=5;i<64;i++){U8 c=folded(p[i]);if(!c)return i>5;if(!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'))return 0;}return 0;}
static int boss_template_valid(U32 kind,const U8* name,const U8* stage){if(!valid_stage(stage))return 0;switch(kind){case 1:return field_matches(name,"CHAR_Shangtsung_b");case 2:return field_matches(name,"CHAR_Goro")||field_matches(name,"CHAR_Kintaro");case 3:return field_matches(name,"CHAR_shaokahn");default:return 0;}}
static const char* mini_boss_id(int goro,int kintaro,U32 coin){if(goro&&kintaro)return coin%2?"CHAR_Kintaro":"CHAR_Goro";if(goro)return "CHAR_Goro";if(kintaro)return "CHAR_Kintaro";return 0;}
#endif
