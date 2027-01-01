#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"

#include "engine/frame_counter.h"
#include "actor/object/set37_actions.h"

// Actor set37: a heart container that a player picks up.

void set37_init(Entity *e);
void set37_demo(Entity *e);

// Animations: frame index, duration, flip and frame bits of every step.
static u8 set37_anim0[] = {0, 255, 0, 0x80};

static u8 set37_hitbox[] = {0, 0, 6, 3, 3, 6, 3, 3, 32};
extern const u8 *const set37_anims[] = {set37_anim0};

static EntityFunc set37_actions[] = {set37_init, set37_move, set37_demo}; // indexed by action

// Set37, 0x0206b5b8: runs the state function for the current action.
void set37(Entity *e) {
    set37_actions[e->action](e);
}

// Starts the object: next state, sprite flags, hitbox and status, and moves it 4 up (y - 4, z = 0x55 - 0x59).
void set37_init(Entity *e) {
    e->action++;
    e->groundFxOffsetY = 1;
    e->spriteSettings.draw = 1;
    e->spriteSettings.shadowType = 1;
    e->hitbox = set37_hitbox;
    e->hurtType = 0x38;
    e->hitType = 0x1f;
    e->statusFlags = 0xd9;
    e->collisionMask = 0x55;
    e->y.HALF.HI -= 4;
    e->z.HALF.HI = 0x55 - 0x59;
}

void adjust(Entity *e);

// Bobs up and down every 8 frames. When a player touches it, the player enters state 8 and the actor goes to the
// pick-up demo and adds a heart container to that player.
void set37_move(Entity *e) {
    static s8 set37_bobOffsets[] = {0, 1, 2, 3, 3, 2, 1, 0}; // z offset, indexed by timer & 7

    if ((frameCounter.frame & 7) == 0) {
        e->timer++;
        e->z.HALF.HI = set37_bobOffsets[e->timer & 7] - 8;
    }
    if (!(e->contactFlags & 0x80)) {
        return;
    }
    playerWork[e->contactedEntity->type].state = 8;
    playerWork[e->contactedEntity->type].stateTimer = 1;
    playerWork[e->contactedEntity->type].facingLock &= 0x7f;
    e->timer = 0x3c;
    e->action++;
    adjust(e);
    e->groundFxOffsetY = 0;
    e->statusFlags &= 0x7f;
    AddHeartUtsuwa(e->contactedEntity->type, 1);
}

// set37_demo, 0x0206b730: stays over the player for 60 frames, then heals them (0xa0) and removes itself.
void set37_demo(Entity *e) {
    adjust(e);
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    AddHeart(e->contactedEntity, 0xa0);
    PutObjWork(e);
}

// adjust, 0x0206b768: follows the contacted entity's position and bits.
void adjust(Entity *e) {
    ObjPosCopy(e->contactedEntity, e);
    e->spriteSettings.oamPriority = e->contactedEntity->spriteSettings.oamPriority;
    e->spriteSettings.drawList = e->contactedEntity->spriteSettings.drawList;
    e->drawFlags.sortPriority = 3;
    e->z.HALF.HI -= 0x10;
}
