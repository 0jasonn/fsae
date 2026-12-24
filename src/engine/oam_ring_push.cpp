#pragma opt_propagation off
#include "global.h"
#include "types.h"
#include "engine/oam_ring.h"

// OamRing_Push (0x020c36fc): copies count records into the staging area of the ring's bank when the range has that
// many free slots left; returns 1 when they were copied
static inline BOOL RangeValid(const OamRing *ring) { return ring->cur <= ring->end + 1 && ring->start <= ring->end; }
static inline u16 Room(const OamRing *ring) { if (RangeValid(ring)) { return ring->end - ring->cur + 1; } return 0; }
static inline BOOL HasRoom(const OamRing *ring, u32 count) { return Room(ring) >= count; }
static inline u8 *Attrs(u32 bank) { return OamRing_banks + bank * 0x540 + 0x100; }
extern "C" s32 OamRing_Push(OamRing *ring, const OamRecord *records, s32 count) {
    s32 i;

    if (HasRoom(ring, count)) {
        OamRecord *out = (OamRecord *)(Attrs(ring->bank)) + ring->cur;
        for (i = 0; i < count; i++) {
            out[i].attr0 = records->attr0;
            out[i].attr1 = records->attr1;
            out[i].attr2 = records->attr2;
            ring->cur = ring->cur + 1;
            records++;
        }
        return 1;
    }
    return 0;
}
#pragma opt_propagation reset
