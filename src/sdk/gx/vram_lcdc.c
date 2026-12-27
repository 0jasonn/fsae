#include "global.h"
#include "types.h"
#include "sdk/gx/gx_vramcnt.h"

// LCDC bank control: ORs the low half of mask into the LCDC bits (sVramState[GX_VRAM_LCDC]), then tail-calls
// GX_VRAMCNT_SetLCDC_ (0x02014858) with the same mask.

// Adds the VRAM banks in mask to those mapped to LCDC.
void GX_SetBankForLCDC(u32 mask) {
    sVramState[GX_VRAM_LCDC] |= (u16)mask;
    GX_VRAMCNT_SetLCDC_(mask);
}
