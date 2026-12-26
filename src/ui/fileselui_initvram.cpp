#include "engine/functions.h"
#include "global.h"
#include "ui/fileselui.h"
#include "sdk/gx/vram_group.h"
#include "sdk/gx/g2.h"
#include "engine/screen_globals.h"

// Read-modify-write of a sub screen BG control register. The old value goes through a local, which the matched code
// needs: with a single expression the address of screenFlags is materialised one statement later.
static inline void setBgControl(volatile u16 *reg, int bits) {
    u16 old = *reg;
    *reg = (old & 0x43) | bits; // keeps the priority and mosaic bits
}

static inline void setBgPriority(volatile u16 *reg, int priority) {
    u16 old = *reg;
    *reg = (old & ~3) | priority;
}

// fileSelUIViewCtrl::initVram (0x020ad528): sets up the graphics mode, the four sub-screen BG controls, clears their
// screen data and sets the blend values in the screen flags block
void fileSelUIViewCtrl_initVram(FileSelUIViewCtrl *self) {
    GXS_SetGraphicsMode(0);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubBGExtPltt(0x80);
    setBgControl((volatile u16 *)0x0400100e, 0x1090);
    setBgControl((volatile u16 *)0x0400100c, 0x5100);
    setBgControl((volatile u16 *)0x0400100a, 0x5300);
    setBgControl((volatile u16 *)0x04001008, 0x150c);
    MIi_CpuClearFast(0, (u8 *)G2S_GetBG1ScrPtr() + 0x600, 0x200);
    MIi_CpuClearFast(0, (u8 *)G2S_GetBG1ScrPtr() + 0x800, 0x800);
    MIi_CpuClearFast(0, (u8 *)G2S_GetBG2ScrPtr() + 0x600, 0x200);
    MIi_CpuClearFast(0, (u8 *)G2S_GetBG2ScrPtr() + 0x800, 0x800);
    setBgPriority((volatile u16 *)0x04001008, 0);
    setBgPriority((volatile u16 *)0x0400100a, 1);
    setBgPriority((volatile u16 *)0x0400100c, 2);
    setBgPriority((volatile u16 *)0x0400100e, 3);
    *(u32 *)((u8 *)&screenFlags + 0xfc) = 4;
    *(u32 *)((u8 *)&screenFlags + 0x100) = 8;
    *(u32 *)((u8 *)&screenFlags + 0x104) = 0xa;
    *(u32 *)((u8 *)&screenFlags + 0x108) = 6;
}
