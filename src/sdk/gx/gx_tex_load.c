#include "sdk/gx/gx_load.h"
#include "sdk/gx/vrambank_api.h"
#include "sdk/gx/gx_vramcnt.h"
#include "sdk/mi/mi_dma.h"
#include "sdk/mi/mi_memory.h"
#include "sdk/gx/gx.h"

// Texture and texture palette upload helpers of the GX library (same scheme as the extended palette helpers).

// LCDC addresses of the texture banks, by bank mask. All addresses and sizes are in units of 0x1000 bytes.
static const struct {
    u16 addr;
    u16 addr2;     // second run when the banks are not contiguous, else 0
    u16 splitSize; // size of the first run then
} sTexStartAddrTable[16] = {
    {0, 0, 0},
    {0x6800, 0, 0},
    {0x6820, 0, 0},
    {0x6800, 0, 0},
    {0x6840, 0, 0},
    {0x6800, 0x6840, 0x20},
    {0x6820, 0, 0},
    {0x6800, 0, 0},
    {0x6860, 0, 0},
    {0x6800, 0x6860, 0x20},
    {0x6820, 0x6860, 0x20},
    {0x6800, 0x6860, 0x40},
    {0x6840, 0, 0},
    {0x6800, 0x6840, 0x20},
    {0x6820, 0, 0},
    {0x6800, 0, 0},
};

// The same for the texture palette banks, by bank mask >> 4
static const u16 sTexPlttStartAddrTable[8] = {
    0, 0x6880, 0x6890, 0x6880, 0x6894, 0, 0x6890, 0x6880,
};

// Matching note: The three texture bank tables are const: mwcc hoists their loads above the texBanks store.

// Takes the texture banks away from the 3D engine and records their addresses for GX_LoadTex.
void GX_BeginLoadTex(void) {
    s32 banks = GX_ResetBankForTex();
    GXi_TexState.texBanks = banks;
    GXi_TexState.texAddr = sTexStartAddrTable[banks].addr << 12;
    GXi_TexState.texAddr2 = sTexStartAddrTable[banks].addr2 << 12;
    GXi_TexState.texSplitSize = sTexStartAddrTable[banks].splitSize << 12;
}

// Copies size bytes of texture data to offset in texture memory, splitting the copy when it crosses into the second
// bank range. The last part is asynchronous when a DMA is set.
void GX_LoadTex(void *src, u32 offset, u32 size) {
    u32 addr2 = GXi_TexState.texAddr2;
    u32 dst;
    u32 firstSize;
    u32 base;
    s32 dmaNo;

    if (addr2 == 0) {
        dst = GXi_TexState.texAddr + offset;
    } else if (offset + size < GXi_TexState.texSplitSize) {
        dst = GXi_TexState.texAddr + offset;
    } else if (offset >= GXi_TexState.texSplitSize) {
        dst = addr2 + offset - GXi_TexState.texSplitSize;
    } else {
        firstSize = GXi_TexState.texSplitSize - offset;
        base = GXi_TexState.texAddr;
        dmaNo = GXi_DmaId;
        if (dmaNo != -1 && firstSize > 0x30) {
            if ((u32)dmaNo > 3) {
                MI_NDmaCopy((u32)(dmaNo - 4), src, (void *)(base + offset), firstSize);
            } else {
                MIi_DmaCopy32((u32)dmaNo, src, (void *)(base + offset), firstSize, 1);
            }
        } else {
            MIi_CpuCopy32(src, (void *)(base + offset), firstSize);
        }
        dmaNo = GXi_DmaId;
        if (dmaNo != -1) {
            if ((u32)dmaNo > 3) {
                MI_NDmaCopyAsync((u32)(dmaNo - 4), (u8 *)src + firstSize, (void *)addr2, size - firstSize, 0, 0);
                return;
            }
            MIi_DmaCopy32Async((u32)dmaNo, (u8 *)src + firstSize, (void *)addr2, size - firstSize, 0, 0, 1);
            return;
        }
        MIi_CpuCopy32((u8 *)src + firstSize, (void *)addr2, size - firstSize);
        return;
    }
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)dmaNo > 3) {
            MI_NDmaCopyAsync((u32)(dmaNo - 4), src, (void *)dst, size, 0, 0);
            return;
        }
        MIi_DmaCopy32Async((u32)dmaNo, src, (void *)dst, size, 0, 0, 1);
        return;
    }
    MIi_CpuCopy32(src, (void *)dst, size);
}

// Waits for the copy and gives the texture banks back to the 3D engine.
void GX_EndLoadTex(void) {
    s32 dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)dmaNo > 3) {
            MI_WaitNDma((u32)(dmaNo - 4));
        } else {
            MI_WaitDma((u32)dmaNo);
        }
    }
    GX_SetBankForTex(GXi_TexState.texBanks);
    GXi_TexState.texBanks = GXi_TexState.texAddr = GXi_TexState.texAddr2 = GXi_TexState.texSplitSize = 0;
}

// Takes the texture palette banks away from the 3D engine and records their address.
void GX_BeginLoadTexPltt(void) {
    s32 banks = GX_ResetBankForTexPltt();
    GXi_TexState.texPlttBanks = banks;
    GXi_TexState.texPlttAddr = sTexPlttStartAddrTable[banks >> 4] << 12;
}

// Copies size bytes to offset in texture palette memory, asynchronously when a DMA is set.
void GX_LoadTexPltt(void *src, u32 offset, u32 size) {
    u32 base = GXi_TexState.texPlttAddr;
    s32 dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)dmaNo > 3) {
            MI_NDmaCopyAsync((u32)(dmaNo - 4), src, (void *)(base + offset), size, 0, 0);
            return;
        }
        MIi_DmaCopy32Async((u32)dmaNo, src, (void *)(base + offset), size, 0, 0, 1);
        return;
    }
    MIi_CpuCopy32(src, (void *)(base + offset), size);
}

// Waits for the copy and gives the texture palette banks back to the 3D engine.
void GX_EndLoadTexPltt(void) {
    s32 dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)dmaNo > 3) {
            MI_WaitNDma((u32)(dmaNo - 4));
        } else {
            MI_WaitDma((u32)dmaNo);
        }
    }
    GX_SetBankForTexPltt(GXi_TexState.texPlttBanks);
    GXi_TexState.texPlttAddr = GXi_TexState.texPlttBanks = 0;
}
