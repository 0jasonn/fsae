// MATCHED (T2 round 20): Pair_Commit 0x02019b5c. Trick: the shared 16-bit store goes through its own PAIR_BUF read, the 64-bit pair copy and the kind byte share one cached buffer pointer.
#include "sdk/os/pair_block.h"
#include "global.h"
#include "types.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/bios/bios_call.h"

#define PAIR_BUF ((PairBufferHeader *)data_02129cac.pair)

s32 Pair_Commit(void) {
    u8 *shared = (u8 *)0x02ffe010;

    if (!(data_02129cac.flags & 1)) {
        return -1;
    }
    PAIR_BUF->shared = *(u16 *)shared;
    {
        PairBufferHeader *b = PAIR_BUF;
        b->pair = *(u64 *)(shared + 0x220);
        b->kind = 3;
    }
    data_02129cb8 = PAIR_BUF->pair;
    PAIR_BUF->crc = 0;
    PAIR_BUF->crc = GetCRC16(0xffff, PAIR_BUF, 0x300);
    MI_CpuCopy8(PAIR_BUF, (void *)0x2000000, 0x300);
    MI_CpuFill8(PAIR_BUF, 0, 0x300);
    data_02129cac.flags = 0;
    return 0;
}
