#include "sdk/gx/gx_load.h"
#include "sdk/mi/mi_dma.h"
#include "sdk/mi/mi_memory.h"
#include "engine/oam_ring.h"

// GX_Load*: copy palette/OAM/OBJ data into the engine A (GX_) or B (GXS_) VRAM, by DMA when GXi_DmaId holds a channel.

// Copies size bytes from src to offset in the main BG palette, by DMA when one is set and the copy is large enough.
void GX_LoadBGPltt(void *src, s32 offset, s32 size) {
    s32 dmaNo;
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 28) {
            if ((u32)dmaNo > 3) {
                if ((((u32)src | (u32)(void *)(0x5000000 + offset) | (u32)size) & 3) == 0) {
                    MI_NDmaCopy((u32)(dmaNo - 4), src, (void *)(0x5000000 + offset), size);
                } else {
                    MIi_CpuCopy16(src, (void *)(0x5000000 + offset), size);
                }
                return;
            }
            MIi_DmaCopy16((u32)dmaNo, src, (void *)(0x5000000 + offset), size, 1);
            return;
        }
    }
    MIi_CpuCopy16(src, (void *)(0x5000000 + offset), size);
}

// Copies size bytes from src to offset in the sub BG palette, by DMA when one is set and the copy is large enough.
void GXS_LoadBGPltt(void *src, s32 offset, s32 size) {
    s32 dmaNo;
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 28) {
            if ((u32)dmaNo > 3) {
                if ((((u32)src | (u32)(void *)(0x5000400 + offset) | (u32)size) & 3) == 0) {
                    MI_NDmaCopy((u32)(dmaNo - 4), src, (void *)(0x5000400 + offset), size);
                } else {
                    MIi_CpuCopy16(src, (void *)(0x5000400 + offset), size);
                }
                return;
            }
            MIi_DmaCopy16((u32)dmaNo, src, (void *)(0x5000400 + offset), size, 1);
            return;
        }
    }
    MIi_CpuCopy16(src, (void *)(0x5000400 + offset), size);
}

// Copies size bytes from src to offset in the main OBJ palette, by DMA when one is set and the copy is large enough.
void GX_LoadOBJPltt(void *src, s32 offset, s32 size) {
    s32 dmaNo;
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 28) {
            if ((u32)dmaNo > 3) {
                if ((((u32)src | (u32)(void *)(0x5000200 + offset) | (u32)size) & 3) == 0) {
                    MI_NDmaCopy((u32)(dmaNo - 4), src, (void *)(0x5000200 + offset), size);
                } else {
                    MIi_CpuCopy16(src, (void *)(0x5000200 + offset), size);
                }
                return;
            }
            MIi_DmaCopy16((u32)dmaNo, src, (void *)(0x5000200 + offset), size, 1);
            return;
        }
    }
    MIi_CpuCopy16(src, (void *)(0x5000200 + offset), size);
}

// Copies size bytes from src to offset in the sub OBJ palette, by DMA when one is set and the copy is large enough.
void GXS_LoadOBJPltt(void *src, s32 offset, s32 size) {
    s32 dmaNo;
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 28) {
            if ((u32)dmaNo > 3) {
                if ((((u32)src | (u32)(void *)(0x5000600 + offset) | (u32)size) & 3) == 0) {
                    MI_NDmaCopy((u32)(dmaNo - 4), src, (void *)(0x5000600 + offset), size);
                } else {
                    MIi_CpuCopy16(src, (void *)(0x5000600 + offset), size);
                }
                return;
            }
            MIi_DmaCopy16((u32)dmaNo, src, (void *)(0x5000600 + offset), size, 1);
            return;
        }
    }
    MIi_CpuCopy16(src, (void *)(0x5000600 + offset), size);
}

// Copies size bytes from src to offset in the main OAM, by DMA when one is set and the copy is large enough.
void GX_LoadOAM(const void *src, u32 offset, u32 size) {
    s32 dmaNo;
    void *dst;

    dst = (void *)(0x7000000 + offset);
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 48) {
            if ((u32)dmaNo > 3) {
                MI_NDmaCopy((u32)(dmaNo - 4), src, dst, size);
                return;
            }
            MIi_DmaCopy32((u32)dmaNo, src, dst, size, 1);
            return;
        }
    }
    MIi_CpuCopy32(src, dst, size);
}

// Copies size bytes from src to offset in the sub OAM, by DMA when one is set and the copy is large enough.
void GXS_LoadOAM(const void *src, u32 offset, u32 size) {
    s32 dmaNo;

    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 48) {
            if ((u32)dmaNo > 3) {
                MI_NDmaCopy((u32)(dmaNo - 4), src, (void *)(0x7000400 + offset), size);
                return;
            }
            MIi_DmaCopy32((u32)dmaNo, src, (void *)(0x7000400 + offset), size, 1);
            return;
        }
    }
    MIi_CpuCopy32(src, (void *)(0x7000400 + offset), size);
}

// Copies size bytes from src to offset in the main OBJ VRAM, by DMA when one is set and the copy is large enough.
void GX_LoadOBJ(void *src, s32 offset, s32 size) {
    s32 dmaNo;
    void *dst;

    dst = (void *)(0x6400000 + offset);
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 48) {
            if ((u32)dmaNo > 3) {
                MI_NDmaCopy((u32)(dmaNo - 4), src, dst, size);
                return;
            }
            MIi_DmaCopy32((u32)dmaNo, src, dst, size, 1);
            return;
        }
    }
    MIi_CpuCopy32(src, dst, size);
}

// Copies size bytes from src to offset in the sub OBJ VRAM, by DMA when one is set and the copy is large enough.
void GXS_LoadOBJ(void *src, s32 offset, s32 size) {
    s32 dmaNo;
    void *dst;

    dst = (void *)(0x6600000 + offset);
    dmaNo = GXi_DmaId;
    if (dmaNo != -1) {
        if ((u32)size > 48) {
            if ((u32)dmaNo > 3) {
                MI_NDmaCopy((u32)(dmaNo - 4), src, dst, size);
                return;
            }
            MIi_DmaCopy32((u32)dmaNo, src, dst, size, 1);
            return;
        }
    }
    MIi_CpuCopy32(src, dst, size);
}
