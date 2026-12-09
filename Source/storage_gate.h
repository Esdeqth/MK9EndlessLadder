#ifndef STORAGE_GATE_H
#define STORAGE_GATE_H
static int storage_range(U32 addr,U32 len,U32 owner,U32 start,U32 size,U32 allocation,U32 state,U32 protect){
 return owner&&owner<=start&&allocation==owner&&state==0x1000&&protect==4&&len&&addr>=start&&addr-start<size&&len<=size-(addr-start);
}
#endif
