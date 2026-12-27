#include "sdk/os/pair_block.h"
#include "global.h"
#include "types.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/bios/bios_call.h"

// The shared 16-bit store goes through its own PAIR_BUF read; the 64-bit copy and the kind byte share one cached buffer
// pointer (needed for the match).

#define PAIR_BUF ((PairBufferHeader *)OSi_DeliverArgState.pair)

// Writes the deliver argument, with its CRC, to the start of main RAM and clears the work buffer. Returns 0, or -1 if
// the argument state is not set up.
s32 OS_EncodeDeliverArg(void) {
    u8 *shared = (u8 *)0x02ffe010;

    if (!(OSi_DeliverArgState.flags & 1)) {
        return -1;
    }
    PAIR_BUF->makerCode = *(u16 *)shared;
    {
        PairBufferHeader *b = PAIR_BUF;
        b->titleId = *(u64 *)(shared + 0x220);
        b->stateFlags = 3;
    }
    OSi_TitleIdLastEncoded = PAIR_BUF->titleId;
    PAIR_BUF->crc = 0;
    PAIR_BUF->crc = GetCRC16(0xffff, PAIR_BUF, 0x300);
    MI_CpuCopy8(PAIR_BUF, (void *)0x2000000, 0x300);
    MI_CpuFill8(PAIR_BUF, 0, 0x300);
    OSi_DeliverArgState.flags = 0;
    return 0;
}
