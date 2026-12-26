#include "sdk/os/pair_block.h"
#include "global.h"
#include "types.h"
#include "sdk/os/pair_setup_api.h"
#include "sdk/mi/mi_memory.h"

typedef struct PairBuffer {
    u8 unk_00[0xc];
    u16 argBufferSize;
    u16 field_0e;
    u8 unk_10[4];
    u8 record[1];
} PairBuffer;


// OS_InitDeliverArgInfo(buf, n) (0x02019b00): clears the 0x300 byte buffer and sets the pair block up on it with flags 3.
// The cursor starts at the record (+0x14), and the field at +0xc is 0x2ec - n.
void OS_InitDeliverArgInfo(void *buf, s32 n) {
    OSi_DeliverArgState.pair = buf;
    MI_CpuFill8(buf, 0, 0x300);
    OSi_DeliverArgState.flags = 3;
    ((PairBuffer *)OSi_DeliverArgState.pair)->argBufferSize = 0x2ec - n;
    ((PairBuffer *)OSi_DeliverArgState.pair)->field_0e = 0;
    OSi_DeliverArgState.cursor = ((PairBuffer *)OSi_DeliverArgState.pair)->record;
    ((PairBuffer *)OSi_DeliverArgState.pair)->record[0] = 0;
    OSi_DeliverArgState.cursor[1] = 0;
}
