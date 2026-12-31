#include "sdk/bios/bios_call.h"

// BIOS call stub: executes the SVC with the arguments already in place and returns.
#pragma thumb on
asm u16 GetCRC16(u16 crc, const void *data, u32 size) {
    nofralloc
    swi 0xe
    bx lr
}
#pragma thumb off
