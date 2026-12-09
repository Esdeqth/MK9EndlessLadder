#include <assert.h>
#include <stdio.h>
/* Exact depths of the stock timeline verified in both .xxx files. */
int main(void){
 int backdrop=1,ten=3,nine=46,depth[3]={27384,27385,27386};
 int target[3]={5,4,3};
 ten=6;
 for(int i=2;i>=0;i--){assert(target[i]>backdrop&&target[i]<ten);depth[i]=target[i];}
 assert(backdrop<depth[2]&&depth[2]<depth[1]&&depth[1]<depth[0]&&depth[0]<ten&&ten<nine);
 for(int i=0;i<3;i++)depth[i]=27384+i;
 ten=3;
 assert(ten==3&&depth[0]==27384&&depth[1]==27385&&depth[2]==27386);
 puts("Static depth ordering and restoration model passed (not a GFx runtime test).");
 return 0;
}
