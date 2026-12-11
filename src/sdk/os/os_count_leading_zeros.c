// Count of leading zero bits (clz), hand-written assembly.
#include "types.h"
#include "sdk/os/frame_asm.h"

// Four short ARM sequences that are only instructions (no C body). Each one matches the ROM byte for byte.

// 0x02019980: count leading zero bits.
asm u32 Bits_CountLeadingZeros(u32 value) {
    clz r0, r0
    bx lr
}
