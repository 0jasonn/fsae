#pragma opt_common_subs off
#include "engine/functions.h"
#include "global.h"
#include "actor/object/tama07_3.h"
#include "engine/player.h"

// Clears the three per-type table entries of the thrown actor
static inline void Tama07_clearSlot(Entity *e) {
    playerWork[e->child->type].unk_0a = 0;
    playerWork[e->child->type].statusFlags &= 0xef;
    playerWork[e->child->type].motionId = 0x14;
}

// tama07_guruguru (0x0207f670). Spins the child: while it is spinning (GetTileHazardType is zero) the subtimer counts up and
// the child's base direction and spin rate follow; when the spin ends, the child's table entries are cleared and the
// actor is removed.
void tama07_guruguru(Entity *e) {
    if (GetTileHazardType(e) != 0) {
        Tama07_clearSlot(e);
        tama07_remove(e);
        return;
    }
    if (playerKeys[e->child->type] != 0) {
        e->subtimer = e->subtimer + 1;
    }
    if (e->subtimer > 0x2d || e->child->iframes != 0) {
        if (e->child->iframes != 0) {
            e->child->knockbackDirection = e->child->knockbackDirection + tama07_releaseDirJitter[Random() & 1];
            e->child->knockbackDirection = e->child->knockbackDirection & 0x1f;
            if ((s8)e->child->iframes > 0) {
                e->child->knockbackDuration = e->child->iframes / 2;
            } else {
                e->child->knockbackDuration = -(s8)e->child->iframes / 2;
            }
        }
        Tama07_clearSlot(e);
        tama07_remove(e);
    } else {
        ObjPosCopy(e->child, e);
        e->y.WORD = e->y.WORD + 1;
        func_0208919c(e->child);
        playerWork[e->child->type].itemsBlocked |= 0x80;
    }
}
#pragma opt_common_subs reset
