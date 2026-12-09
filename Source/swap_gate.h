/* Select from ordinary future opponents only. Ignore case and one-letter costume suffix. */
static unsigned char folded(unsigned char c){return c>='a'&&c<='z'?(unsigned char)(c-32):c;}
static unsigned base_len(const unsigned char *p){unsigned n=0;while(n<64&&p[n])n++;if(n>=8&&n<64&&p[n-2]=='_'&&folded(p[n-1])>='A'&&folded(p[n-1])<='Z')n-=2;return n;}
static int same_fighter(const unsigned char *a,const unsigned char *b){unsigned n=base_len(a);if(n!=base_len(b))return 0;for(unsigned i=0;i<n;i++)if(folded(a[i])!=folded(b[i]))return 0;return 1;}
static unsigned choose_slot(const unsigned char *r,unsigned seed){unsigned first=seed%5;for(unsigned i=0;i<5;i++){unsigned s=2+(first+i)%5;const unsigned char *p=r+0x110+s*0xc0;if(!same_fighter(p,r+0x110)&&!same_fighter(p,r+0x1d0))return s;}return 0;}
