#include "engine/functions.h"
#include "sdk/mi/mi_memory.h"
#include "types.h"
#include "global.h"
#include "engine/oam_ring.h"

// OamRing_ResetAll (OamRing_ResetAll): hides every OBJ entry of the three banks (attribute 0 becomes 0xc0) and marks all
// OBJ slots and affine groups free (0xffff in the tag tables).
void OamRing_ResetAll(void) {
    MIi_CpuClear16(0xc0, OamRing_attrs0, 0x400);
    MIi_CpuClear16(0xc0, OamRing_attrs1, 0x400);
    MIi_CpuClear16(0xc0, OamRing_attrs2, 0x400);
    MIi_CpuClear16(0xffff, OamRing_banks, 0x100);
    MIi_CpuClear16(0xffff, OamRing_banks1, 0x100);
    MIi_CpuClear16(0xffff, OamRing_banks2, 0x100);
    MIi_CpuClear16(0xffff, OamRing_affineTags0, 0x40);
    MIi_CpuClear16(0xffff, OamRing_affineTags1, 0x40);
    MIi_CpuClear16(0xffff, OamRing_affineTags2, 0x40);
}

#pragma opt_common_subs off
// Whether the tag entries start..end (inclusive) are all free
static inline BOOL IsFree(u16 *tags, u32 start, u32 end) {
    u16 *p = tags + start;
    u16 *last = tags + end;

    for (; p <= last; p++) {
        if (*p != 0xffff) {
            return FALSE;
        }
    }
    return TRUE;
}

// OamRing_Alloc (0x020c35a4): reserves count OBJ slots from start in the tag table of the bank, and the affine groups
// that go with them, under a new owner id; returns 1 when both ranges were free.
// The (s16) cast on the cursor store is needed for the match (it keeps the register value of start for both stores).
extern "C" s32 OamRing_Alloc(OamRing *ring, u32 start, u32 count, u32 bank) {
    u16 *tags = (u16 *)(OamRing_banks + bank * 0x540);
    u16 end = (u16)(start + (count - 1));

    if (IsFree(tags, start, end)) {
        ring->id = OamRing_idCounter++;
        ring->start = start;
        ring->end = end;
        ring->cur = (s16)start;
        MIi_CpuClear16(ring->id, tags + start, (end - start + 1) * 2);
    } else {
        return 0;
    }

    u16 affineStart = (u16)(start >> 2);
    u16 affineEnd = (u16)((u16)(count >> 2) - 1 + affineStart);
    u16 *affineTags = (u16 *)((u8 *)tags + 0x500);
    if (IsFree(affineTags, affineStart, affineEnd)) {
        ring->affineStart = affineStart;
        ring->affineEnd = affineEnd;
        ring->affineCur = affineStart;
        MIi_CpuClear16(ring->id, affineTags + affineStart, (affineEnd - affineStart + 1) * 2);
    } else {
        return 0;
    }
    ring->active = 1;
    ring->bank = bank;
    return 1;
}
#pragma opt_common_subs reset
