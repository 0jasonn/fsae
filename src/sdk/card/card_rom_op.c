#include "sdk/card/card.h"
static inline u32 swap32(u32 n) {
    return ((n & 0xff000000) >> 24) | ((n & 0x00ff0000) >> 8)
        | ((n & 0x0000ff00) << 8) | (n << 24);
}
// Waits for the card interface to be free and writes an 8-byte ROM command: the command byte, then the 32-bit address.
void CARDi_SetRomOp(u32 command, u32 address) {
    u32 a = address >> 8;
    a |= command << 24;
    u32 b = address << 24;
    while (*(volatile u32 *)0x040001a4 & 0x80000000) {}
    volatile u16 *control = (volatile u16 *)0x040001a0;
    *control = (*control & ~0x2000) | 0xc000;
    *(volatile u32 *)0x040001a8 = swap32(a);
    *(volatile u32 *)0x040001ac = swap32(b);
}
