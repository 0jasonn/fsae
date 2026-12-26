#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"

// set37.cpp: 0x0206b5b8 .. 0x0206b7d4, 5 functions. Address -> name:
//   0x0206b5b8 set37, 0x0206b5d4 set37_init, 0x0206b648 set37_move, 0x0206b730 set37_demo, 0x0206b768 adjust

extern EntityFunc set37Table[];        // set37Table, indexed by action
extern const u8 set37Hitbox[];         // set37Hitbox
extern const s8 set37BobTable[];       // set37BobTable, indexed by timer & 7
#include "engine/frame_counter.h"
#include "actor/object/set37_actions.h"

// Set37, 0x0206b5b8: runs the state function for the current action.
void set37(Entity *e) {
    set37Table[e->action](e);
}

// set37_init (0x0206b5d4), between set37 and set37_move.

extern const u8 set37Hitbox[]; // set37Hitbox

// Starts the object: next state, sprite flags, hitbox and status, and moves it 4 up (y - 4, z = 0x55 - 0x59).
void set37_init(Entity *e) {
    e->action++;
    e->groundFxOffsetY = 1;
    e->spriteSettings.draw = 1;
    e->spriteSettings.shadowType = 1;
    e->hitbox = set37Hitbox;
    e->hurtType = 0x38;
    e->hitType = 0x1f;
    e->statusFlags = 0xd9;
    e->collisionMask = 0x55;
    e->y.HALF.HI -= 4;
    e->z.HALF.HI = 0x55 - 0x59;
}

// Set37 heart container actor (module set37). Address -> name:
//   0x0206b648 set37_move (original name)

extern const s8 set37BobTable[]; // set37Table bob offsets, indexed by timer & 7
void adjust(Entity *e);          // 0x0206b768, defined below

// Bobs up and down every 8 frames. When a player touches it, the player enters state 8 and the actor goes to the
// pick-up demo and adds a heart container to that player.
void set37_move(Entity *e) {
    if ((frameCounter.frame & 7) == 0) {
        e->timer++;
        e->z.HALF.HI = set37BobTable[e->timer & 7] - 8;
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

void adjust(Entity *e);

// set37_demo, 0x0206b730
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
