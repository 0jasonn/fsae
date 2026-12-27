#include "sdk/gx/g2.h"
#include "sdk/mi/mi_dma.h"
#include "sdk/mi/mi_memory.h"
#include "engine/oam_ring.h"

// Copies screen data to offset in the screen block of sub engine BG0, by DMA when one is set and size is over 0x1c.
void GXS_LoadBG0Scr(void *src, s32 offset, s32 size) {
    s32 dmaNo;
    void *dstBase;

    dstBase = G2S_GetBG0ScrPtr();
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 0x1c) {
            if ((u32)dmaNo > 3) {
                if ((((u32)src | (u32)((u8 *)dstBase + offset) | (u32)size) & 3) == 0) {
                    MI_NDmaCopy((u32)(dmaNo - 4), src, (u8 *)dstBase + offset, size);
                } else {
                    MIi_CpuCopy16(src, (u8 *)dstBase + offset, size);
                }
                return;
            }
            MIi_DmaCopy16((u32)dmaNo, src, (u8 *)dstBase + offset, size, 1);
            return;
        }
    }
    MIi_CpuCopy16(src, (u8 *)dstBase + offset, size);
}

// Copies screen data to offset in the screen block of sub engine BG1, by DMA when one is set and size is over 0x1c.
void GXS_LoadBG1Scr(void *src, s32 offset, s32 size) {
    s32 dmaNo;
    void *dstBase;

    dstBase = G2S_GetBG1ScrPtr();
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 0x1c) {
            if ((u32)dmaNo > 3) {
                if ((((u32)src | (u32)((u8 *)dstBase + offset) | (u32)size) & 3) == 0) {
                    MI_NDmaCopy((u32)(dmaNo - 4), src, (u8 *)dstBase + offset, size);
                } else {
                    MIi_CpuCopy16(src, (u8 *)dstBase + offset, size);
                }
                return;
            }
            MIi_DmaCopy16((u32)dmaNo, src, (u8 *)dstBase + offset, size, 1);
            return;
        }
    }
    MIi_CpuCopy16(src, (u8 *)dstBase + offset, size);
}

// Copies screen data to offset in the screen block of sub engine BG2, by DMA when one is set and size is over 0x1c.
void GXS_LoadBG2Scr(void *src, s32 offset, s32 size) {
    s32 dmaNo;
    void *dstBase;

    dstBase = G2S_GetBG2ScrPtr();
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 0x1c) {
            if ((u32)dmaNo > 3) {
                if ((((u32)src | (u32)((u8 *)dstBase + offset) | (u32)size) & 3) == 0) {
                    MI_NDmaCopy((u32)(dmaNo - 4), src, (u8 *)dstBase + offset, size);
                } else {
                    MIi_CpuCopy16(src, (u8 *)dstBase + offset, size);
                }
                return;
            }
            MIi_DmaCopy16((u32)dmaNo, src, (u8 *)dstBase + offset, size, 1);
            return;
        }
    }
    MIi_CpuCopy16(src, (u8 *)dstBase + offset, size);
}

// Copies screen data to offset in the screen block of main engine BG3, by DMA when one is set and size is over 0x1c.
void GX_LoadBG3Scr(void *src, s32 offset, s32 size) {
    s32 dmaNo;
    void *dstBase;

    dstBase = G2_GetBG3ScrPtr();
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 0x1c) {
            if ((u32)dmaNo > 3) {
                if ((((u32)src | (u32)((u8 *)dstBase + offset) | (u32)size) & 3) == 0) {
                    MI_NDmaCopy((u32)(dmaNo - 4), src, (u8 *)dstBase + offset, size);
                } else {
                    MIi_CpuCopy16(src, (u8 *)dstBase + offset, size);
                }
                return;
            }
            MIi_DmaCopy16((u32)dmaNo, src, (u8 *)dstBase + offset, size, 1);
            return;
        }
    }
    MIi_CpuCopy16(src, (u8 *)dstBase + offset, size);
}

// Copies screen data to offset in the screen block of sub engine BG3, by DMA when one is set and size is over 0x1c.
void GXS_LoadBG3Scr(void *src, s32 offset, s32 size) {
    s32 dmaNo;
    void *dstBase;

    dstBase = G2S_GetBG3ScrPtr();
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 0x1c) {
            if ((u32)dmaNo > 3) {
                if ((((u32)src | (u32)((u8 *)dstBase + offset) | (u32)size) & 3) == 0) {
                    MI_NDmaCopy((u32)(dmaNo - 4), src, (u8 *)dstBase + offset, size);
                } else {
                    MIi_CpuCopy16(src, (u8 *)dstBase + offset, size);
                }
                return;
            }
            MIi_DmaCopy16((u32)dmaNo, src, (u8 *)dstBase + offset, size, 1);
            return;
        }
    }
    MIi_CpuCopy16(src, (u8 *)dstBase + offset, size);
}

// Copies character data to offset in the character block of sub engine BG0, by DMA when one is set and size is over
// 0x30.
void GXS_LoadBG0Char(void *src, s32 offset, s32 size) {
    s32 dmaNo;
    void *dstBase;

    dstBase = G2S_GetBG0CharPtr();
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 0x30) {
            if ((u32)dmaNo > 3) {
                MI_NDmaCopy((u32)(dmaNo - 4), src, (u8 *)dstBase + offset, size);
                return;
            }
            MIi_DmaCopy32((u32)dmaNo, src, (u8 *)dstBase + offset, size, 1);
            return;
        }
    }
    MIi_CpuCopy32(src, (u8 *)dstBase + offset, size);
}

// Copies character data to offset in the character block of sub engine BG1, by DMA when one is set and size is over
// 0x30.
void GXS_LoadBG1Char(void *src, s32 offset, s32 size) {
    s32 dmaNo;
    void *dstBase;

    dstBase = G2S_GetBG1CharPtr();
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 0x30) {
            if ((u32)dmaNo > 3) {
                MI_NDmaCopy((u32)(dmaNo - 4), src, (u8 *)dstBase + offset, size);
                return;
            }
            MIi_DmaCopy32((u32)dmaNo, src, (u8 *)dstBase + offset, size, 1);
            return;
        }
    }
    MIi_CpuCopy32(src, (u8 *)dstBase + offset, size);
}

// Copies character data to offset in the character block of sub engine BG2, by DMA when one is set and size is over
// 0x30.
void GXS_LoadBG2Char(void *src, s32 offset, s32 size) {
    s32 dmaNo;
    void *dstBase;

    dstBase = G2S_GetBG2CharPtr();
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 0x30) {
            if ((u32)dmaNo > 3) {
                MI_NDmaCopy((u32)(dmaNo - 4), src, (u8 *)dstBase + offset, size);
                return;
            }
            MIi_DmaCopy32((u32)dmaNo, src, (u8 *)dstBase + offset, size, 1);
            return;
        }
    }
    MIi_CpuCopy32(src, (u8 *)dstBase + offset, size);
}

// Copies character data to offset in the character block of sub engine BG3, by DMA when one is set and size is over
// 0x30.
void GXS_LoadBG3Char(void *src, s32 offset, s32 size) {
    s32 dmaNo;
    void *dstBase;

    dstBase = G2S_GetBG3CharPtr();
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 0x30) {
            if ((u32)dmaNo > 3) {
                MI_NDmaCopy((u32)(dmaNo - 4), src, (u8 *)dstBase + offset, size);
                return;
            }
            MIi_DmaCopy32((u32)dmaNo, src, (u8 *)dstBase + offset, size, 1);
            return;
        }
    }
    MIi_CpuCopy32(src, (u8 *)dstBase + offset, size);
}
