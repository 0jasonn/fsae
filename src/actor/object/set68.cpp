#include "engine/functions.h"
#include "global.h"
#include "actor/object/set66.h"

// Actor set68: small effects of the set69 scene, driven by the bits of area mask 0. Type 0 plays an animation; type 1
// (type01_*) rises and gathers at the middle.

// Runs the handler of the actor's type. (Provisional name.)
void Set68(Entity *e) {
    set68_typeActions[e->type](e);
}

// Plays animation 1, with a sound on every second marked frame, until bit 0 of area mask 0 is set.
void set68_type0(Entity *e) {
    if (e->action == 0) {
        e->action = 1;
        e->spriteSettings.draw = 1;
        e->spriteSettings.drawList = 1;
        e->spriteSettings.oamPriority = 1;
        e->drawFlags.sortPriority = 3;
        InitAnimationForceUpdate(e, 1);
    }
    UpdateAnimationSingleFrame(e);
    if (e->frame & 1) {
        e->frame = 0;
        e->timer = e->timer ^ 1;
        if (e->timer != 0) {
            SoundReq(0x21d);
        }
    }
    if (em12_typeMasks[0] & 1) {
        PutObjWork(e);
    }
}

// Runs the handler of the current action.
void set68_type1(Entity *e) {
    set68_type1Actions[e->action](e);
}

// Starts animation 3 with speed 0x280.
void type01_init(Entity *e) {
    e->action = 1;
    e->subtimer = e->type2;
    e->speed = 0x280;
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 3;
    InitAnimationForceUpdate(e, 3);
}

// Once bit 1 of area mask 0 is set, moves to y 0x104 and waits 30 frames.
void type01_up(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (!(em12_typeMasks[0] & 2)) {
        return;
    }
    MoveDir(e);
    if (e->y.HALF.HI > 0x104) {
        return;
    }
    e->y.HALF.HI = 0x104;
    e->action = 2;
    e->timer = 0x1e;
}

// After the wait, sets area mask 0 to 4 and heads for x 0x1f8, faster the farther away it is.
void type01_wait(Entity *e) {
    s16 x;

    UpdateAnimationSingleFrame(e);
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    e->action = 3;
    em12_typeMasks[0] = 4;
    x = e->x.HALF.HI;
    if (x > 0x1f8) {
        e->direction = 0x18;
        e->speed = (x - 0x1f8) << 1;
    } else {
        e->direction = 8;
        e->speed = (0x1f8 - x) << 1;
    }
}

// Moves until bit 3 of area mask 0 is set, then removes itself.
void type01_center(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if (e->speed != 0) {
        MoveDir(e);
    }
    if (!(em12_typeMasks[0] & 8)) {
        return;
    }
    PutObjWork(e);
}
