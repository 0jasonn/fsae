#include "engine/functions.h"
#include "engine/bg_char.h"

// BG0CNT to BG3CNT of the main engine, then of the sub engine.
u16 *const bgCntRegs[] = {
    (u16 *)0x04000008, (u16 *)0x0400000a, (u16 *)0x0400000c, (u16 *)0x0400000e,
    (u16 *)0x04001008, (u16 *)0x0400100a, (u16 *)0x0400100c, (u16 *)0x0400100e,
};

// Provisional name. Read tile dimensions from the background control bits and display mode.
void BgScreen_GetTileDimensions(u32 *widthTiles, u32 *heightTiles, s32 screen) {
    u32 size;
    u32 layer;
    s32 mode;

    size = (*bgCntRegs[screen] & 0xc000) >> 14;
    layer = screen & 3;
    if (screen <= 3) {
        mode = *(volatile u32 *)0x04000000 & 7;
    } else {
        mode = *(volatile u32 *)0x04001000 & 7;
    }
    if ((layer == 2 && (mode == 2 || mode >= 4)) || (layer == 3 && mode >= 1)) {
        *widthTiles = 0x10 << size;
        *heightTiles = 0x10 << size;
    } else {
        *widthTiles = (size & 1) ? 0x40 : 0x20;
        *heightTiles = (size & 2) ? 0x40 : 0x20;
    }
}
