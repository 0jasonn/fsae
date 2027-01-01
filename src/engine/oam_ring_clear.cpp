#pragma opt_propagation off
#include "global.h"
#include "types.h"
#include "sdk/gx/gx.h"
#include "sdk/os/dc_cache.h"
#include "sdk/mi/mi_dma.h"
#include "sdk/mi/mi_memory.h"
#include "engine/oam_ring.h"

static inline u16 Count(const OamRing *ring) { return ring->end - ring->start + 1; }
static inline u32 Used(const OamRing *ring) { if (OamRing_rangeValid(ring)) { return Count(ring) * 8; } return 0; }
static inline u8 *Block(u32 bank) { return OamRing_banks + bank * 0x540; }
// OamRing_Clear (0x020c39c4): fills the ring's staging slots with 0xc0 (the whole used range by DMA or CPU when the ring
// loads with GX(S)_LoadOAM, attribute 0 of each slot otherwise) and rewinds both cursors
extern "C" void OamRing_Clear(OamRing *ring) {
    if (ring->active != 0) {
        u32 bytes = Used(ring);
        u8 *dst = OamRing_attrs(ring->bank) + ring->start * 8;
        DC_InvalidateRange(dst, bytes);
        u32 dmaNo = (u32)GXi_DmaId;
        if (dmaNo > 3) {
            dmaNo = (u32)-1;
        }
        if (dmaNo != (u32)-1) {
            MIi_DmaFill32(dmaNo, dst, 0xc0, bytes, 1);
        } else {
            MIi_CpuClear32(0xc0, dst, bytes);
        }
    } else {
        u8 *block = Block(ring->bank);
        u16 *dst = (u16 *)(block + 0x100 + ring->start * 8);
        u16 count = (u16)(ring->end - ring->start + 1);
        u16 i = 0;
        if (count != 0) {
            do {
                *dst = 0xc0;
                dst += 4;
            } while (++i < count);
        }
    }
    ring->cur = ring->start;
    ring->affineCur = ring->affineStart;
}
#pragma opt_propagation reset
