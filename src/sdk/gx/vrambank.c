#include "global.h"
#include "types.h"
#include "sdk/gx/vrambank_api.h"
#include "sdk/gx/gx_vramcnt.h"

// The six sVramBank externs are records of sVramState that have symbols of their own (see sdk/gx/gx_vramcnt.h).

extern u16 sVramBankBgExtPltt; // GX_VRAM_BGEXTPLTT
extern u16 sVramBankObjExtPltt; // GX_VRAM_OBJEXTPLTT
extern u16 sVramBankTex; // GX_VRAM_TEX
extern u16 sVramBankTexPltt; // GX_VRAM_TEXPLTT
extern u16 sVramBankSubBgExtPltt; // GX_VRAM_SUB_BGEXTPLTT
extern u16 sVramBankSubObjExtPltt; // GX_VRAM_SUB_OBJEXTPLTT

// VRAM bank reset helpers. Each clears one display control bit (main DISPCNT at 0x04000000, sub DISPCNT at
// 0x04001000) and then resets one bank record in the 0x02129864 table through resetBankForX_, returning its banks.

// Turns off main BG extended palettes and releases their banks; returns the banks.
u32 GX_ResetBankForBGExtPltt(void) {
    *(volatile u32 *)0x4000000 &= ~0x40000000;
    return resetBankForX_(&sVramBankBgExtPltt);
}

// Turns off main OBJ extended palettes and releases their bank; returns the bank.
u32 GX_ResetBankForOBJExtPltt(void) {
    *(volatile u32 *)0x4000000 &= ~0x80000000;
    return resetBankForX_(&sVramBankObjExtPltt);
}

// Releases the texture banks and returns them.
u32 GX_ResetBankForTex(void) {
    return resetBankForX_(&sVramBankTex);
}

// Releases the texture palette banks and returns them.
u32 GX_ResetBankForTexPltt(void) {
    return resetBankForX_(&sVramBankTexPltt);
}

// Turns off sub BG extended palettes and releases their bank; returns the bank.
u32 GX_ResetBankForSubBGExtPltt(void) {
    *(volatile u32 *)0x4001000 &= ~0x40000000;
    return resetBankForX_(&sVramBankSubBgExtPltt);
}

// Turns off sub OBJ extended palettes and releases their bank; returns the bank.
u32 GX_ResetBankForSubOBJExtPltt(void) {
    *(volatile u32 *)0x4001000 &= ~0x80000000;
    return resetBankForX_(&sVramBankSubObjExtPltt);
}
