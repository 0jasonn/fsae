#include "sdk/gx/gx_load.h"
#include "sdk/gx/gx_vramcnt.h"
#include "sdk/gx/vrambank_api.h"
#include "sdk/gx/vram_bank_bits_api.h"
#include "sdk/mi/mi_dma.h"
#include "sdk/mi/mi_memory.h"
#include "engine/oam_ring.h"

// Extended palette and texture upload helpers of the GX library: the Begin call maps the VRAM banks to the LCDC and
// records their address, the Load calls copy into them (by DMA when OamRing_dmaNo holds a channel), the End call waits
// for the copy and maps the banks back.

void GX_BeginLoadBGExtPltt(void) {
    s32 banks = GX_ResetBankForBGExtPltt();
    GXi_ExtPlttState.mainBgBanks = banks;
    switch (banks) {
    case 0:
        break;
    case 0x10:
        GXi_ExtPlttState.mainBgAddr = 0x6880000;
        GXi_ExtPlttState.mainBgOffset = 0;
        break;
    case 0x40:
        GXi_ExtPlttState.mainBgAddr = 0x6894000;
        GXi_ExtPlttState.mainBgOffset = 0x4000;
        break;
    case 0x20:
    case 0x60:
        GXi_ExtPlttState.mainBgAddr = 0x6890000;
        GXi_ExtPlttState.mainBgOffset = 0;
        break;
    }
}

void GX_LoadBGExtPltt(void *src, u32 offset, u32 size) {
    void *dst = (void *)(GXi_ExtPlttState.mainBgAddr + offset - GXi_ExtPlttState.mainBgOffset);
    s32 dmaNo = OamRing_dmaNo;
    if (dmaNo != -1) {
        if ((u32)dmaNo > 3) {
            MI_NDmaCopyAsync((u32)(dmaNo - 4), src, dst, size, 0, 0);
            return;
        }
        MIi_DmaCopy32Async((u32)dmaNo, src, dst, size, 0, 0, 1);
        return;
    }
    MIi_CpuCopy32(src, dst, size);
}

void GX_EndLoadBGExtPltt(void) {
    s32 dmaNo = OamRing_dmaNo;
    if (dmaNo != -1) {
        if ((u32)dmaNo > 3) {
            MI_WaitNDma((u32)(dmaNo - 4));
        } else {
            MI_WaitDma((u32)dmaNo);
        }
    }
    GX_SetBankForBGExtPltt((s32)GXi_ExtPlttState.mainBgBanks);
    GXi_ExtPlttState.mainBgOffset = GXi_ExtPlttState.mainBgAddr = GXi_ExtPlttState.mainBgBanks = 0;
}

void GX_BeginLoadOBJExtPltt(void) {
    s32 banks = GX_ResetBankForOBJExtPltt();
    GXi_ExtPlttState.mainObjBanks = banks;
    switch (banks) {
    case 0:
        break;
    case 0x20:
        GXi_ExtPlttState.mainObjAddr = 0x6890000;
        break;
    case 0x40:
        GXi_ExtPlttState.mainObjAddr = 0x6894000;
        break;
    }
}

void GX_LoadOBJExtPltt(void *src, u32 offset, u32 size) {
    u32 base = GXi_ExtPlttState.mainObjAddr;
    s32 dmaNo = OamRing_dmaNo;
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

void GX_EndLoadOBJExtPltt(void) {
    s32 dmaNo = OamRing_dmaNo;
    if (dmaNo != -1) {
        if ((u32)dmaNo > 3) {
            MI_WaitNDma((u32)(dmaNo - 4));
        } else {
            MI_WaitDma((u32)dmaNo);
        }
    }
    GX_SetBankForOBJExtPltt(GXi_ExtPlttState.mainObjBanks);
    GXi_ExtPlttState.mainObjAddr = GXi_ExtPlttState.mainObjBanks = 0;
}

void GXS_BeginLoadBGExtPltt(void) {
    GXi_ExtPlttState.subBgBanks = GX_ResetBankForSubBGExtPltt();
}

void GXS_LoadBGExtPltt(void *src, u32 offset, u32 size) {
    s32 dmaNo = OamRing_dmaNo;
    if (dmaNo != -1) {
        if ((u32)dmaNo > 3) {
            MI_NDmaCopyAsync((u32)(dmaNo - 4), src, (void *)(0x6898000 + offset), size, 0, 0);
            return;
        }
        MIi_DmaCopy32Async((u32)dmaNo, src, (void *)(0x6898000 + offset), size, 0, 0, 1);
        return;
    }
    MIi_CpuCopy32(src, (void *)(0x6898000 + offset), size);
}

void GXS_EndLoadBGExtPltt(void) {
    s32 dmaNo = OamRing_dmaNo;
    if (dmaNo != -1) {
        if ((u32)dmaNo > 3) {
            MI_WaitNDma((u32)(dmaNo - 4));
        } else {
            MI_WaitDma((u32)dmaNo);
        }
    }
    GX_SetBankForSubBGExtPltt(GXi_ExtPlttState.subBgBanks);
    GXi_ExtPlttState.subBgBanks = 0;
}

void GXS_BeginLoadOBJExtPltt(void) {
    GXi_ExtPlttState.subObjBanks = GX_ResetBankForSubOBJExtPltt();
}

void GXS_LoadOBJExtPltt(void *src, u32 offset, u32 size) {
    s32 dmaNo = OamRing_dmaNo;
    if (dmaNo != -1) {
        if ((u32)dmaNo > 3) {
            MI_NDmaCopyAsync((u32)(dmaNo - 4), src, (void *)(0x68a0000 + offset), size, 0, 0);
            return;
        }
        MIi_DmaCopy32Async((u32)dmaNo, src, (void *)(0x68a0000 + offset), size, 0, 0, 1);
        return;
    }
    MIi_CpuCopy32(src, (void *)(0x68a0000 + offset), size);
}

void GXS_EndLoadOBJExtPltt(void) {
    s32 dmaNo = OamRing_dmaNo;
    if (dmaNo != -1) {
        if ((u32)dmaNo > 3) {
            MI_WaitNDma((u32)(dmaNo - 4));
        } else {
            MI_WaitDma((u32)dmaNo);
        }
    }
    GX_SetBankForSubOBJExtPltt(GXi_ExtPlttState.subObjBanks);
    GXi_ExtPlttState.subObjBanks = 0;
}
