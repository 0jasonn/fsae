#include "engine/functions.h"
#include "ui/stagesel_common.h"

// Actor tama0d: a thrown object that bounces on the ground and drops an item when hit.

void tama0d_init(Entity *e);
void tama0d_move(Entity *e);
void tama0d_move2(Entity *e);
void tama0d_move3(Entity *e);
void tama0d_move4(Entity *e);

// Indexed by e->action
static const EntityFunc tama0d_actions[] = {tama0d_init, tama0d_move, tama0d_move2, tama0d_move3, tama0d_move4};
static const u16 tama0d_speeds[] = {256, 192, 320, 288}; // Random start speed
// Item released by a hit, 0xff = none
static const u8 tama0d_dropItems[] = {0, 0xff, 0, 2, 1, 0xff, 0, 1, 2, 0xff, 1, 0, 3, 0xff, 0, 0};
static const u8 tama0d_hitbox[] = {0, 0, 0, 0, 0, 0, 4, 4, 10};

// Tama0d, 0x0207cea8. A contact flagged with bit 7 (and at least 0x84) releases a random child and removes the
// actor; otherwise runs the action of the table.
void Tama0d(Entity *e) {
    if ((e->contactFlags & 0x80) != 0 && e->contactFlags >= 0x84) {
        Entity *child;
        u8 kind = tama0d_dropItems[Random() & 0xf];
        if (kind != 0xff) {
            child = GetSetWork(0, kind, 1);
            if (child != 0) {
                ObjPosCopy(e, child);
            }
        }
        child = GetSetWork(0xf, 6, 0);
        if (child != 0) {
            ObjPosCopy(e, child);
        }
        PutObjWork(e);
    } else {
        tama0d_actions[e->action](e);
    }
}

// tama0d_init, 0x0207cf44. Starts the actor with a random speed from the table and the first animation.
void tama0d_init(Entity *e) {
    u32 settings;
    e->action = 1;
    settings = *(u32 *)&e->spriteSettings;
    e->timer = 8;
    e->groundFxOffsetY = 3;
    e->spriteSettings.draw = 1;
    e->spriteSettings.shadowType = 1;
    e->zVelocity = 0x30000;
    e->speed = tama0d_speeds[Random() & 3];
    e->drawFlags.sortPriority = 3;
    e->hitbox = tama0d_hitbox;
    InitAnimationForceUpdate(e, 0xa);
}

// Flies and falls; the hit box is switched on after 8 frames. On landing it bounces and goes on to action 2.
void tama0d_move(Entity *e) {
    s32 timer = e->timer - 1;
    e->timer = timer;
    if ((timer & 0xff) == 0) {
        e->statusFlags = e->statusFlags | 0x80;
    }
    UpdateAnimationSingleFrame(e);
    MoveDir(e);
    if (UpdateGravity(e, 0x1800) != 0) {
        return;
    }
    e->action = 2;
    e->zVelocity = 0x1c000;
    e->statusFlags = e->statusFlags | 0x10;
}

// tama0d_move2, 0x0207d034. Falls to the next action when the gravity update reports the ground.
void tama0d_move2(Entity *e) {
    UpdateAnimationSingleFrame(e);
    MoveDir(e);
    if (UpdateGravity(e, 0x1800) == 0) {
        e->action = 3;
        e->zVelocity = 0x12000;
    }
}

// tama0d_move3, 0x0207d06c. Falls to the last action and sets the collision mask.
void tama0d_move3(Entity *e) {
    UpdateAnimationSingleFrame(e);
    MoveDir(e);
    if (UpdateGravity(e, 0x1800) != 0) {
        return;
    }
    e->action = 4;
    e->zVelocity = 0xe000;
    e->collisionMask = 0x21aa;
}

// Blinks during the last bounce and is removed when it lands.
void tama0d_move4(Entity *e) {
    e->spriteSettings.draw = frameCounter.frame & 1;
    UpdateAnimationSingleFrame(e);
    MoveDir(e);
    if (UpdateGravity(e, 0x1800) != 0) {
        return;
    }
    PutObjWork(e);
}
