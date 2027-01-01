#include "global.h"
#include "types.h"
#include "engine/functions.h"
#include "engine/oam_ring.h"
#include "sdk/os/dc_cache.h"
#include "sdk/gx/gx_load.h"
#include "engine/res_cursor_api.h"

typedef void (*CopyFunc)(const void *src, u32 dst, u32 size);

// Copy function of each bank; only the first two entries are filled
static CopyFunc OamRing_copyFuncs[5] = {VramObj_Copy16, VramObj_Copy16Offset};

// Whether the cursor and the range of the affine groups are consistent
static inline BOOL AffineValid(const OamRing *ring) {
    return ring->affineCur <= ring->affineEnd + 1 && ring->affineStart <= ring->affineEnd;
}

// Flushes the staged records of the range and loads them with GX(S)_LoadOAM
static inline void LoadOam(OamRing *ring, u32 bank, u8 *attrs) {
    u32 first = ring->start * 8;
    u16 bytes = (u16)((ring->end - ring->start + 1) * 8);
    u16 offset = (u16)first;

    DC_FlushRange(attrs + ring->start * 8, bytes);
    switch (bank) {
    case 0:
        GX_LoadOAM(attrs + first, offset, bytes);
        break;
    case 1:
        GXS_LoadOAM(attrs + first, offset, bytes);
        break;
    }
}

// Copies attributes 0 to 2 of each slot with the copy function of the bank
static inline void CopyObjects(OamRing *ring) {
    u8 *src = OamRing_attrs(ring->bank) + ring->start * 8;
    u16 count = (u16)(ring->end - ring->start + 1);
    u16 offset = (u16)(ring->start * 8);
    u16 i = 0;
    CopyFunc copy = OamRing_copyFuncs[ring->bank];

    if (count != 0) {
        do {
            copy(src, offset, 6);
            offset = (u16)(offset + 8);
            src += 8;
        } while (++i < count);
    }
}

// Copies the matrix parameter of the four records of each affine group
static inline void CopyAffine(OamRing *ring) {
    u8 *src = OamRing_attrs(ring->bank) + ring->affineStart * 0x20;
    u16 count = (u16)(ring->affineEnd - ring->affineStart + 1);
    u16 offset = (u16)(ring->affineStart * 0x20);
    u16 i = 0;
    CopyFunc copy = OamRing_copyFuncs[ring->bank];

    if (count != 0) {
        do {
            copy(src + 6, offset + 6, 2);
            copy(src + 0xe, offset + 0xe, 2);
            copy(src + 0x16, offset + 0x16, 2);
            copy(src + 0x1e, offset + 0x1e, 2);
            offset = (u16)(offset + 0x20);
            src += 0x20;
        } while (++i < count);
    }
}

// OamRing_Flush (0x020c37c8): sends the staging area of the ring to OAM
extern "C" void OamRing_Flush(OamRing *ring) {
    if (ring->active != 0) {
        LoadOam(ring, ring->bank, OamRing_attrs(ring->bank));
    } else {
        CopyObjects(ring);
        if (AffineValid(ring)) {
            CopyAffine(ring);
        }
    }
}
