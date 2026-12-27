#include "global.h"
#include "types.h"
#include "sdk/gx/vram_group.h"
#include "sdk/gx/gx_vramcnt.h"

// Gives the VRAM banks in mask to the sub engine backgrounds; the banks it had go back to LCDC.
void GX_SetBankForSubBG(s32 mask) {
    sVramState[GX_VRAM_LCDC] = (sVramState[GX_VRAM_LCDC] | sVramState[GX_VRAM_SUB_BG]) & ~mask;
    sVramState[GX_VRAM_SUB_BG] = mask;
    if (mask <= 0x80) {
        if (mask >= 0x80) {
            goto set248;
        }
        if (mask > 4) {
            goto lcdc;
        }
        if (mask < 0 || mask == 0) {
            goto lcdc;
        }
        if (mask == 4) {
            *(u8 *)0x04000242 = 0x84;
        }
    } else {
        if (mask != 0x180) {
            goto lcdc;
        }
        *(u8 *)0x04000249 = 0x81;
set248:
        *(u8 *)0x04000248 = 0x81;
    }
lcdc:
    GX_VRAMCNT_SetLCDC_(sVramState[GX_VRAM_LCDC]);
}
