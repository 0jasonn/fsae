#include "engine/functions.h"
#include "actor/object/tama05.h"

// Actor tama05: a shot that stays on its parent until it is fired (hasshaSet).

// tama05_init, 0x0207e834. Sets the sprite, the animation from the direction, and the hitbox; a type 3 actor gets
// its own speed and damage; type2 0 starts the wait state, anything else runs hasshaSet.
void tama05_init(Entity *e) {
    e->spriteSettings.draw = 1;
    e->animationState = ((e->direction + 4) & 0x18) >> 3;
    e->hitbox = tama05_hitbox;
    if (e->type == 3) {
        e->groundFxOffsetY = 6;
        e->z.HALF.HI = -4;
        e->attackDamage = 4;
    }
    if (e->type2 == 0) {
        e->action = 1;
        ObjPosCopyOfs32(e->parent, e, 0, tama05_yOffsets[e->animationState] << 16);
        InitAnimationForceUpdate(e, e->animationState);
    } else {
        hasshaSet(e);
    }
}

// Follows the parent until its frame has bit 0 set, then lets go of it and is fired; type 3 also fires a second shot,
// turned by 6 direction steps.
void tama05_wait(Entity *e) {
    Entity *tama;
    UpdateAnimationSingleFrame(e);
    ObjPosCopyOfs32(e->parent, e, 0, tama05_yOffsets[e->animationState] << 16);
    if ((e->parent->frame & 1) == 0) {
        return;
    }
    if (e->type == 3) {
        tama = GetTamaWork(5);
        if (tama != 0) {
            tama->type = 3;
            tama->type2 = 1;
            tama->direction = (e->direction + 6) & 0x1f;
            tama->parent = e->parent;
            ObjPosCopy(e, tama);
        }
    }
    prtInfoDel(e);
    hasshaSet(e);
}

// tama05_move, 0x0207e984. Animates the actor and tests the walls: a type 3 actor copies its position to an object
// when it touched a wall, the others are removed when the wall mask of their direction is hit.
void tama05_move(Entity *e) {
    Entity *target;
    UpdateAnimationSingleFrame(e);
    func_0208b644(e);
    UpdateCollisionLayer(e);
    if (e->type != 3) {
        if ((e->wallFlags & tama05_wallMasks[e->direction >> 3]) != 0) {
            PutObjWork(e);
        }
        return;
    }
    if (e->wallFlags != 0) {
        target = GetSetWork(0xf, 0xd, 0);
        if (target != 0) {
            ObjPosCopy(e, target);
        }
        PutObjWork(e);
    }
}
