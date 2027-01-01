#include "engine/functions.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/mi/mi_dma.h"
#include "sdk/os/dc_cache.h"
#include "engine/oam_ring.h"
#include "engine/res_player_api.h"
#include "types.h"
#include "global.h"
#include "engine/bg_palette_api.h"

// Offset of the BGxCNT register of every BG whose extended palette slot depends on it, by BG (main 0..3, sub 0..3);
// 0 for the others.
static const u16 bgExtPlttCntOffsets[] = {0x8, 0xa, 0, 0, 0x1008, 0x100a, 0, 0};

// Copies palette data with the DMA channel of the OAM ring, or with the CPU when it has none.
static inline void CopyPalette(const void *src, void *dst, u32 size) {
    s32 dmaNo = (u32)GXi_DmaId > 3 ? -1 : GXi_DmaId;

    if (dmaNo != -1) {
        MIi_DmaCopy16(dmaNo, src, dst, size, 1);
    } else {
        MIi_CpuCopy16(src, dst, size);
    }
}

// BgPalette_Load (0x020c4574, provisional name): uploads the BG palette of the screen (main or sub palette memory). With a table (count
// at +0, id list at +4) piece i of 16 or 256 colours (by format) goes to slot ids[i]; without one the whole palette.
void BgPalette_Load(s32 screen, u8 *palette, u8 *table) {
    s32 count;
    s32 i;
    u32 dstOffset;
    u32 size;
    u32 srcOffset;
    u16 id;
    const NNSG2dPaletteData *pltData;
    u32 base;

    pltData = (const NNSG2dPaletteData *)palette;
    DC_FlushRange(pltData->pRawData, pltData->szByte);
    base = screen <= 3 ? 0x5000000 : 0x5000400;
    if (table != NULL) {
        switch (pltData->fmt) {
        case 3:
            size = 0x20;
            break;
        case 4:
            size = 0x200;
            break;
        default:
            size = 0;
            break;
        }
        count = ((const NNSG2dPaletteCompressInfo *)table)->numPalette;
        for (i = 0; i < count; i++) {
            id = ((const NNSG2dPaletteCompressInfo *)table)->pPlttIdxTable[i];
            srcOffset = size * i;
            dstOffset = size * id;
            CopyPalette((const u8 *)pltData->pRawData + srcOffset, (u8 *)base + dstOffset, size);
        }
    } else {
        CopyPalette(pltData->pRawData, (void *)base, pltData->szByte);
    }
}

// BgExtPalette_ResolveSlot (provisional name): the index of the value in bgExtPlttCntOffsets; when that register offset is zero
// the index is returned, otherwise index + 2 when bit 0x2000 of the halfword at the register is set.
u32 BgExtPalette_ResolveSlot(u32 index) {
    u16 value;

    value = bgExtPlttCntOffsets[index];
    if (value == 0) {
        return index;
    }
    if ((*(u16 *)((u32)value + 0x4000000) & 0x2000) != 0) {
        index += 2;
    }
    return index;
}

// BgPalette_LoadSelect (provisional name): when useExt is set, the slot is resolved and the extended BG palette loads, otherwise
// the plain BG palette loads.
void BgPalette_LoadSelect(s32 screen, u32 useExt, u8 *palette, u8 *table) {
    if (useExt != 0) {
        BgExtPalette_Load((s32)BgExtPalette_ResolveSlot(screen), palette, table);
    } else {
        BgPalette_Load(screen, palette, table);
    }
}

static inline BOOL IsBgExtPlttEnabled(s32 screen) {
    BOOL enabled;

    if (screen <= 3) {
        enabled = (*(volatile u32 *)0x4000000 & 0x40000000) != 0;
    } else {
        enabled = (*(volatile u32 *)0x4001000 & 0x40000000) != 0;
    }
    return enabled;
}

// BgPalette_LoadAuto (provisional name): uses the extended palette according to DISPCNT bit 30 of the screen when the
// screen data has format 0 (+6) and color mode 1 (+4); otherwise when the palette kind is not 3 and the format is not 1.
void BgPalette_LoadAuto(s32 screen, u8 *palette, u8 *flagTable, u8 *loadTable) {
    if (((const NNSG2dScreenData *)flagTable)->screenFormat == 0 && ((const NNSG2dScreenData *)flagTable)->colorMode == 1) {
        BgPalette_LoadSelect(screen, IsBgExtPlttEnabled(screen), palette, loadTable);
    } else {
        BgPalette_LoadSelect(screen, ((const NNSG2dPaletteData *)palette)->fmt != 3 && ((const NNSG2dScreenData *)flagTable)->screenFormat != 1, palette, loadTable);
    }
}
