#ifndef TEST_FLOOR_MODEL_H
#define TEST_FLOOR_MODEL_H
/* Release-path numbering: no debug offset or forced initial opponent. */
static U32 test_active_offset(void){return 0U;}
static U32 test_floor_number(U32 offset,U32 n){return offset+n;}
static U32 test_floor(U32 n){return test_floor_number(test_active_offset(),n);}
static U32 test_boss_count(U32 offset,U32 wins){return (offset+wins)/10-offset/10;}
#endif
