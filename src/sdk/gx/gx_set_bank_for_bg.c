#include "sdk/gx/gx.h"
#include "sdk/gx/gx_vramcnt.h"

// Maps the VRAM banks in mask to the main BG (TwlSDK GX_SetBankForBG). The banks that were on the LCDC or on the BG
// before are released first. Each case programs the VRAMCNT registers of the banks of the combination: 0x81 = enable,
// MST 1, offset 0; 0x89, 0x91, 0x99 = the same with offset 1, 2, 3.
void GX_SetBankForBG(s32 mask) {
    volatile u8 *vramcntA = (volatile u8 *)0x4000240;
    volatile u8 *vramcntB = (volatile u8 *)0x4000241;
    volatile u8 *vramcntC = (volatile u8 *)0x4000242;
    volatile u8 *vramcntD = (volatile u8 *)0x4000243;
    volatile u8 *vramcntE = (volatile u8 *)0x4000244;
    volatile u8 *vramcntF = (volatile u8 *)0x4000245;
    volatile u8 *vramcntG = (volatile u8 *)0x4000246;

    data_02129864[GX_VRAM_LCDC] = (data_02129864[GX_VRAM_LCDC] | data_02129864[GX_VRAM_BG]) & ~mask;
    data_02129864[GX_VRAM_BG] = mask;
    switch (mask) {
    case 0:
        break;
    case 8:
        *vramcntD = 0x81;
        break;
    case 12:
        *vramcntD = 0x89;
    case 4:
        *vramcntC = 0x81;
        break;
    case 14:
        *vramcntD = 0x91;
    case 6:
        *vramcntC = 0x89;
    case 2:
        *vramcntB = 0x81;
        break;
    case 15:
        *vramcntD = 0x99;
    case 7:
        *vramcntC = 0x91;
    case 3:
        *vramcntB = 0x89;
    case 1:
        *vramcntA = 0x81;
        break;
    case 11:
        *vramcntA = 0x81;
        *vramcntB = 0x89;
        *vramcntD = 0x91;
        break;
    case 13:
        *vramcntD = 0x91;
    case 5:
        *vramcntA = 0x81;
        *vramcntC = 0x89;
        break;
    case 9:
        *vramcntA = 0x81;
        *vramcntD = 0x89;
        break;
    case 10:
        *vramcntB = 0x81;
        *vramcntD = 0x89;
        break;
    case 0x70:
        *vramcntG = 0x99;
    case 0x30:
        *vramcntF = 0x91;
    case 0x10:
        *vramcntE = 0x81;
        break;
    case 0x50:
        *vramcntG = 0x91;
        *vramcntE = 0x81;
        break;
    case 0x60:
        *vramcntG = 0x89;
    case 0x20:
        *vramcntF = 0x81;
        break;
    case 0x40:
        *vramcntG = 0x81;
        break;
    }
    GX_VRAMCNT_SetLCDC_(data_02129864[GX_VRAM_LCDC]);
}
