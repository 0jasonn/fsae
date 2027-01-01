#include "engine/functions.h"

// Actor tama01: a shot that flashes between two palettes and flies until it hits a wall.

void tama01_init(Entity *e);
void tama01_move0(Entity *e);
void tama01_move1(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 tama01_anim0[] = {0, 8, 0, 1, 1, 8, 0, 0x80, 8, 0};

static const EntityFunc tama01_actions[] = {tama01_init, tama01_move0, tama01_move1};
static const u8 tama01_hitbox[] = {0, 0, 2, 1, 1, 2, 2, 2};
extern const u8 *const tama01_anims[] = {tama01_anim0};

// Tama01, 0x0207df5c. A contact with bit 7 set and a kind up to 7 removes the actor; otherwise runs the action.
void Tama01(Entity *e) {
    if ((e->contactFlags & 0x80) != 0 && (e->contactFlags & 0x7f) <= 7) {
        PutObjWork(e);
        return;
    }
    tama01_actions[e->action](e);
}

// tama01_init, 0x0207df98. Advances the action, sets the timer to 8 and the first animation.
void tama01_init(Entity *e) {
    e->action = e->action + 1;
    e->timer = 8;
    e->spriteSettings.draw = 1;
    e->hitbox = tama01_hitbox;
    InitAnimationForceUpdate(e, 0);
}

// tama01_move0, 0x0207dfd8. Counts the timer down and advances the action at zero. Every second frame toggles the
// sprite palette, then moves the actor.
void tama01_move0(Entity *e) {
    e->timer = e->timer - 1;
    if (e->timer == 0) {
        e->action = e->action + 1;
    }
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 1) != 0) {
        e->frame = 0;
        e->spriteSettings.palette = e->spriteSettings.palette ^ 1;
    }
    MoveDir(e);
    UpdateCollisionLayer(e);
}

// tama01_move1, 0x0207e04c. Like tama01_move0 without the timer; removes the actor when a wall was hit.
void tama01_move1(Entity *e) {
    UpdateAnimationSingleFrame(e);
    if ((e->frame & 1) != 0) {
        e->frame = 0;
        e->spriteSettings.palette = e->spriteSettings.palette ^ 1;
    }
    tamaMove3(e);
    UpdateCollisionLayer(e);
    if (e->wallFlags != 0) {
        PutObjWork(e);
    }
}
