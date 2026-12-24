#pragma opt_propagation off
#include "global.h"
#include "types.h"
#include "engine/oam_ring.h"

// OamRing_Push (0x020c36fc): copies count records into the staging area of the ring's bank when the range has that
// many free slots left; returns 1 when they were copied
static inline u16 Room(const OamRing *ring) { if (OamRing_rangeValid(ring)) { return ring->end - ring->cur + 1; } return 0; }
static inline BOOL HasRoom(const OamRing *ring, u32 count) { return Room(ring) >= count; }
extern "C" s32 OamRing_Push(OamRing *ring, const OamRecord *records, s32 count) {
    s32 i;

    if (HasRoom(ring, count)) {
        OamRecord *out = (OamRecord *)(OamRing_attrs(ring->bank)) + ring->cur;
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
