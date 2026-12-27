#include "engine/functions.h"
#include "actor/object/tama07.h"
#include "global.h"
#include "actor/object/tama07_3.h"
#include "engine/player.h"

// Tama07 family (module tama07).

// Tama07, 0x0207f488. Runs the state table entry that func_02085294 picks.
void Tama07(Entity *e) {
    tama07_actions[func_02085294()](e);
}

// tama07_normal, 0x0207f4b0. Drops the link to the parent once the parent is dead, then runs the action.
void tama07_normal(Entity *e) {
    if (e->parent != 0) {
        if (e->parent->health == 0) {
            e->parent = 0;
        }
    }
    tama07_normalActions[e->action](e);
}

// tama07_damage, 0x0207f4e8. While the contact flags are 0x83 or less the actor is caught by the contacted actor (it
// becomes its child); otherwise it is removed through tama07_remove.
void tama07_damage(Entity *e) {
    if (e->contactFlags <= 0x83) {
        e->action = 2;
        e->subtimer = 0;
        e->spriteSettings.draw = 1;
        e->statusFlags = 0;
        e->z.HALF.HI = 0;
        e->child = e->contactedEntity;
        e->child->z.HALF.HI = 0;
        if (e->parent != 0) {
            VARS(Vars_Tama07Parent, e->parent)->carried = e->contactedEntity;
        }
        InitAnimationForceUpdate(e, 4);
        return;
    }
    tama07_remove(e);
}

// tama07_init, 0x0207f550. Sets the start state from the direction: the sprite flags, the animation, the offset from
// the table and the hitbox.
void tama07_init(Entity *e) {
    e->action = 1;
    e->timer = 0x78;
    e->groundFxOffsetY = 4;
    e->spriteSettings.draw = 1;
    e->spriteSettings.shadowType = 1;
    // the (u16) cast keeps the shifted direction in its own register
    e->animationState = (u16)(e->direction >> 3);
    e->x.HALF.HI = e->x.HALF.HI + tama07_startOffsets[(u8)(e->direction >> 3) * 2];
    e->y.HALF.HI = e->y.HALF.HI + tama07_startOffsets[(u8)(e->direction >> 3) * 2 + 1];
    e->z.HALF.HI = e->z.HALF.HI - 4;
    e->hitbox = tama07_hitbox;
    InitAnimationForceUpdate(e, (u8)(e->direction >> 3));
}

// tama07_move, 0x0207f5ec. Counts the timer down; while the child is alive and the timer runs, it toggles bit 0 of
// the sprite settings and clears bit 7 of the status flags at 0x1e. Otherwise the actor is removed.
void tama07_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    e->timer = e->timer - 1;
    if (func_0208b644(e) == 0 || e->timer == 0) {
        tama07_remove(e);
        return;
    }
    UpdateCollisionLayer(e);
    if (e->timer == 0x1e) {
        e->statusFlags = e->statusFlags & 0x7f;
    }
    if (e->timer < 0x1e) {
        e->spriteSettings.draw = e->spriteSettings.draw ^ 1;
    }
}

#pragma opt_common_subs off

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

// tama07_remove, 0x0207f830 (name a guess). Clears the parent's link to this actor and removes it.
void tama07_remove(Entity *e) {
    if (e->parent != 0) {
        e->parent->child = 0;
    }
    PutObjWork(e);
}
