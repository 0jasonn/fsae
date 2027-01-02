#include "engine/functions.h"
#include "actor/object/tama07.h"
#include "global.h"
#include "actor/object/tama07_3.h"
#include "engine/player.h"

// Actor tama07: a shot that catches what it hits; a caught player is held and spun (guruguru) until they break free.

void tama07_normal(Entity *e);
void tama07_damage(Entity *e);
void tama07_init(Entity *e);
void tama07_move(Entity *e);
void tama07_guruguru(Entity *e);

// Indexed by GetObjNextFunction()
static const EntityFunc tama07_actions[] = {tama07_normal, tama07_damage, tama07_remove, tama07_remove, tama07_remove};
static const u8 tama07_releaseDirJitter[] = {4, 0xfc}; // Steps added to the released child's direction
static const u8 tama07_hitbox[] = {0, 0, 4, 2, 2, 4, 4, 4}; // hitbox of the Tama07 family
static const EntityFunc tama07_normalActions[] = {tama07_init, tama07_move, tama07_guruguru}; // Indexed by e->action

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 tama07_anim0[] = {2, 6, 2, 0, 3, 6, 2, 0, 4, 6, 2, 0x80, 0xc, 0};
static const u8 tama07_anim1[] = {5, 6, 1, 0, 6, 6, 1, 0, 7, 6, 1, 0x80, 0xc, 0};
static const u8 tama07_anim2[] = {2, 6, 0, 0, 3, 6, 0, 0, 4, 6, 0, 0x80, 0xc, 0};
static const u8 tama07_anim3[] = {5, 6, 0, 0, 6, 6, 0, 0, 7, 6, 0, 0x80, 0xc, 0};
static const u8 tama07_anim4[] = {0, 15, 0, 0, 1, 15, 0, 0x80, 8, 0};

static const s16 tama07_startOffsets[] = {0, -6, 6, 0, 0, 6, -6, 0}; // (x, y) start offset, per direction quarter
extern const u8 *const tama07_anims[] = {tama07_anim0, tama07_anim1, tama07_anim2, tama07_anim3, tama07_anim4};

// Tama07, 0x0207f488. Runs the state table entry that GetObjNextFunction picks.
void Tama07(Entity *e) {
    tama07_actions[GetObjNextFunction(e)](e);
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

// On a contact up to 0x83 catches the contacted actor as its child and holds it; otherwise removes itself.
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

// Flies until it is blocked or 120 frames are up. In the last 30 it blinks and can no longer hit.
void tama07_move(Entity *e) {
    UpdateAnimationSingleFrame(e);
    e->timer = e->timer - 1;
    if (tamaMove2(e) == 0 || e->timer == 0) {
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
    playerWork[e->child->type].moveLock = 0;
    playerWork[e->child->type].statusFlags &= 0xef;
    playerWork[e->child->type].motionId = 0x14;
}

// Holds the caught player in place. The player gets free after 46 frames with keys pressed, or when hit (then knocked
// back); a hazard tile ends it too.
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
        PlCancelItems(e->child);
        playerWork[e->child->type].itemsBlocked |= 0x80;
    }
}
#pragma opt_common_subs reset

// Clears the parent's link to this actor and removes it. (Provisional name.)
void tama07_remove(Entity *e) {
    if (e->parent != 0) {
        e->parent->child = 0;
    }
    PutObjWork(e);
}
