#include "global.h"
#include "types.h"
#include "sdk/gx/g2.h"

// Screen base address of BG2 / BG3 in the main and sub engines. The DISPCNT BG mode decides the layout: text/affine
// backgrounds use the 2KB screen blocks of the BGCNT screen base, extended backgrounds use 16KB blocks when the BGCNT
// bitmap bit is set. The main engine adds the DISPCNT screen base; mode 6 (large bitmap) has no screen block.

// Returns the VRAM address of the screen data of main engine BG2 for the current BG mode.
void *G2_GetBG2ScrPtr(void) {
    u32 mode = *(volatile u32 *)0x4000000 & 7;
    u16 bgcnt = *(volatile u16 *)0x400000c;
    u32 base = (*(volatile u32 *)0x4000000 & 0x38000000) >> 27;
    u32 baseOffset = base << 16;
    u32 block = (u32)(bgcnt & 0x1f00) >> 8;

    switch (mode) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        return (void *)(0x6000000 + baseOffset + (block << 11));
    case 5:
        if ((bgcnt & 0x80) != 0) {
            return (void *)(0x6000000 + (block << 14));
        }
        return (void *)(0x6000000 + baseOffset + (block << 11));
    case 6:
        return (void *)0x6000000;
    }
    return NULL;
}

// Returns the VRAM address of the screen data of sub engine BG2 for the current BG mode.
void *G2S_GetBG2ScrPtr(void) {
    u32 mode = *(volatile u32 *)0x4001000 & 7;
    u16 bgcnt = *(volatile u16 *)0x400100c;
    u32 block = (u32)(bgcnt & 0x1f00) >> 8;

    switch (mode) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        return (void *)(0x6200000 + (block << 11));
    case 5:
        if ((bgcnt & 0x80) != 0) {
            return (void *)(0x6200000 + (block << 14));
        }
        return (void *)(0x6200000 + (block << 11));
    case 6:
        return NULL;
    }
    return NULL;
}

// Returns the VRAM address of the screen data of main engine BG3 for the current BG mode.
void *G2_GetBG3ScrPtr(void) {
    u32 mode = *(volatile u32 *)0x4000000 & 7;
    u16 bgcnt = *(volatile u16 *)0x400000e;
    u32 base = (*(volatile u32 *)0x4000000 & 0x38000000) >> 27;
    u32 baseOffset = base << 16;
    u32 block = (u32)(bgcnt & 0x1f00) >> 8;

    switch (mode) {
    case 0:
    case 1:
    case 2:
        return (void *)(0x6000000 + baseOffset + (block << 11));
    case 3:
    case 4:
    case 5:
        if ((bgcnt & 0x80) != 0) {
            return (void *)(0x6000000 + (block << 14));
        }
        return (void *)(0x6000000 + baseOffset + (block << 11));
    case 6:
        return NULL;
    }
    return NULL;
}

// Returns the VRAM address of the screen data of sub engine BG3 for the current BG mode.
void *G2S_GetBG3ScrPtr(void) {
    u32 mode = *(volatile u32 *)0x4001000 & 7;
    u16 bgcnt = *(volatile u16 *)0x400100e;
    u32 block = (u32)(bgcnt & 0x1f00) >> 8;

    switch (mode) {
    case 0:
    case 1:
    case 2:
        return (void *)(0x6200000 + (block << 11));
    case 3:
    case 4:
    case 5:
        if ((bgcnt & 0x80) != 0) {
            return (void *)(0x6200000 + (block << 14));
        }
        return (void *)(0x6200000 + (block << 11));
    case 6:
        return NULL;
    }
    return NULL;
}
