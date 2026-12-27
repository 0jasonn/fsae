#include "sdk/card/card.h"

// Returns the card ROM status (command 0xd6). Returns 0x20 without asking the card when bit 29 of the boot card ID is
// clear.
u32 CARDi_ReadRomStatusCore(void) {
    volatile u32 *flags = (volatile u32 *)0x02fffc00;
    volatile u32 *romControl;
    u32 control;
    if ((*flags & 0x20000000) == 0) {
        return 0x20;
    }
    CARDi_SetRomOp(0xd6, 0);
    romControl = (volatile u32 *)0x040001a4;
    control = *(volatile u32 *)0x02fffae0;
    control &= ~0x07000000;
    control |= 0xa7000000;
    control &= ~0x1fff;
    *romControl = control;
    while ((*romControl & 0x00800000) == 0) {}
    return *(volatile u32 *)0x04100010;
}
