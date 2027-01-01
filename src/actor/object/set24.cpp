#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"

// Actor set24: throws another entity (contactedEntity) through the air until it lands.

void set24_init(Entity *e);
void set24_move(Entity *e);

static u8 set24_hitbox[] = {0, 0, 6, 3, 3, 6, 6, 6};
static EntityFunc set24_stateTable[] = {set24_init, set24_move}; // indexed by e->action

// Dispatcher: runs the handler for the current action.
void Set24(Entity *e) {
    set24_stateTable[e->action](e);
}

// Init: starts a short upward flight in a random direction.
void set24_init(Entity *e) {
    e->action++;
    e->hitbox = set24_hitbox;
    e->zVelocity = 0x1c000;
    e->direction = Random() & 0x1f;
    e->speed = 0x100;
    e->timer = 10;
}

// Flies sideways for the timer, then only falls; contactedEntity follows. On landing, puts that entity in draw list 3
// and removes this actor.
void set24_move(Entity *e) {
    if (e->timer != 0) {
        MoveDir(e);
        e->timer--;
    } else {
        LinearMoveUpdate(e);
    }
    if (UpdateGravity(e, 0x2400) != 0) {
        e->contactedEntity->spriteSettings.drawList = 0;
    } else {
        e->contactedEntity->spriteSettings.drawList = 3;
        PutObjWork(e);
    }
    e->contactedEntity->x.WORD = e->x.WORD;
    e->contactedEntity->y.WORD = e->y.WORD;
    e->contactedEntity->z.WORD = e->z.WORD;
}
