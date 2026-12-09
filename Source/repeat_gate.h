/* One bounded experiment, no opponent table writes. */
static int repeat_gate(unsigned long mode,unsigned long pos,unsigned long first,unsigned long used,int same){return mode==2&&pos==1&&first&&!used&&same;}
