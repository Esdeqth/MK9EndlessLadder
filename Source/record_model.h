#ifndef RECORD_MODEL_H
#define RECORD_MODEL_H
#define RECORD_LIMIT 999999990UL
static int record_parse(const char* s,U32* out){
 U32 n=0,i=0;
 if(!s||!s[0])return 0;
 for(;s[i];i++){
  if(i>=9||s[i]<'0'||s[i]>'9')return 0;
  U32 d=(U32)(s[i]-'0');if(n>(RECORD_LIMIT-d)/10)return 0;n=n*10+d;
 }
 *out=n;return 1;
}
static char* record_decimal(char* p,U32 n){char tmp[10];U32 k=0;do{tmp[k++]=(char)('0'+n%10);n/=10;}while(n);while(k)*p++=tmp[--k];*p=0;return p;}
static U32 record_best(U32 previous,U32 wins){return wins>previous&&wins<=RECORD_LIMIT?wins:previous;}
static int record_result_valid(U32 wins,U32 on){return wins<=RECORD_LIMIT&&on==wins+1;}
#endif
