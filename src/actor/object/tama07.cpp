#include "engine/functions.h"
#include "actor/object/tama07.h"

// Tama07 family, address -> name (original names from symbols.txt; the names of tama07_remove is a guess):
//   0x0207f488 Tama07, 0x0207f4b0 tama07_normal, 0x0207f4e8 tama07_damage
//   0x0207f550 tama07_init (tama07_remove is in tama07_2.cpp)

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
