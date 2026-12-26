#include "sdk/os/pair_block.h"
#include "global.h"
#include "types.h"
#include "sdk/os/pair_restore_api.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/bios/bios_call.h"


// The pair buffer is re-read from the block at every use (the original keeps no local copy of the pointer).
#define PAIR_BUF ((u8 *)OSi_DeliverArgState.pair)

// OS_DecodeDeliverArg() (0x02019c0c): copies the saved 0x300-byte buffer from main RAM back into the pair buffer and
// checks its CRC. A matching CRC enables the pair (flags = 1) and clears bit 0 of the kind byte; otherwise the buffer
// is cleared and the main arena is disabled.
s32 OS_DecodeDeliverArg(void) {
    u16 savedCrc;

    if (OS_IsValidDeliverArg() == 0) {
        return -1;
    }
    if (PAIR_BUF == NULL) {
        return -1;
    }
    MI_CpuCopy8((const void *)0x2000000, PAIR_BUF, 0x300);
    savedCrc = *(u16 *)(PAIR_BUF + 0x10);
    *(u16 *)(PAIR_BUF + 0x10) = 0;
    *(u16 *)(PAIR_BUF + 0x10) = GetCRC16(0xffff, PAIR_BUF, 0x300);
    if (savedCrc != *(u16 *)(PAIR_BUF + 0x10)) {
        MI_CpuFill8(PAIR_BUF, 0, 0x300);
        OS_SetDeliverArgStateInvalid();
        return 0;
    }
    PAIR_BUF[9] &= 0xfe;
    OSi_DeliverArgState.flags = 1;
    return 0;
}
