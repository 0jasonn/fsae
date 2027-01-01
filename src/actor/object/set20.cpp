#include "engine/functions.h"
#include "global.h"

// Actor set20: a short animated object that hurts what it touches. The hitbox follows the animation frame, and the
// object is removed at the end of the animation.

void set20_init(Entity *e);
void set20_move(Entity *e);

static const u8 set20_hitbox1[] = {0, 0, 0, 0, 0, 0, 16, 16, 20};
static const u8 set20_hitbox0[] = {0, 0, 0, 0, 0, 0, 6, 6, 10};
static const EntityFunc set20_stateTable[] = {set20_init, set20_move}; // indexed by e->action
static const u8 set20_hitbox2[] = {0, 0, 0, 0, 0, 0, 12, 12, 16};
// Hitbox per frame (frames 0 to 4)
static const u8 *const set20_hitboxTable[] = {
    set20_hitbox0, set20_hitbox0, set20_hitbox1, set20_hitbox2, set20_hitbox2,
};

// Dispatcher: runs the handler for the current action.
void Set20(Entity *e) {
    set20_stateTable[e->action](e);
}

// Init: starts the animation and sound, sets the hitbox and the combat stats.
void set20_init(Entity *e) {
    if ((e->layer & 0xc000) == 0) {
        ResolveCollisionLayer(e);
    }
    e->action++;
    e->spriteSettings.draw = 1;
    e->groundFxOffsetY = 0;
    e->statusFlags = 0x98;
    e->hitType = 0xb;
    e->hurtType = 0x16;
    e->attackDamage = 10;
    e->attackKnockback = 0x10;
    e->hitbox = set20_hitboxTable[0];
    e->collisionMask = 0x7ff;
    InitAnimationForceUpdate(e, 1);
    AddCheckSlot(e);
    EnqueueSFX(3);
}

// Updates the animation. A set flag in the frame byte removes the entity. Otherwise the hitbox follows the frame, or
// the status bit 0x80 is cleared for frames 5 and up.
void set20_move(Entity *e) {
    u8 frame;

    UpdateAnimationSingleFrame(e);
    frame = e->frame;
    if (frame & 0x80) {
        RemoveCheckSlot(e);
        PutObjWork(e);
        return;
    }
    if (frame < 5) {
        e->hitbox = set20_hitboxTable[frame];
    } else {
        e->statusFlags &= 0x7f;
    }
}
