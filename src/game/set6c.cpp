#include "engine/functions.h"
#include "engine/irq.h"
#include "engine/player.h"
#include "global.h"

// Object 0x6c: a mark that follows the player and bobs above it, until its timer runs out.

void set6c_init(Entity *e);
void set6c_move(Entity *e);

static EntityFunc set6cFuncs[] = {set6c_init, set6c_move};

// Object 0x6c: calls the handler selected by e->action.
void Set6c(Entity *e) {
    set6cFuncs[e->action](e);
}

// set6c_init(OBJ_WORK_*) (0x0209de18): attaches the object to the current player's entity
void set6c_init(Entity *e) {
    if (e->type == 0) {
        e->spriteSettings.draw = 1;
        e->spriteSettings.palette = localPlayerWork->entity->type + 7;
        e->contactedEntity = localPlayerWork->entity;
    } else {
        e->spriteSettings.draw = 2;
    }
    e->spriteSettings.drawList = 0;
    e->spriteSettings.oamPriority = 1;
    e->timer = e->type2;
    e->action++;
    InitAnimationForceUpdate(e, 0);
    set6c_move(e);
}

static const s8 set6cBobOffsets[] = {-28, -27, -26, -25, -24, -25, -26, -27}; // z offsets of the bobbing cycle

// set6c_move(OBJ_WORK_*) (0x0209dec0): follows the x and y of the owner, bobs z, and removes the object when its timer
// runs out
void set6c_move(Entity *e) {
    Entity *owner = e->contactedEntity;

    e->x.HALF.HI = owner->x.HALF.HI;
    e->y.HALF.HI = owner->y.HALF.HI;
    e->z.HALF.HI = owner->z.HALF.HI + set6cBobOffsets[e->subtimer & 7];
    if (e->type == 1) {
        e->z.HALF.HI -= 8;
    }
    if (frameState.frameCount & 1) {
        e->subtimer++;
    }
    if (e->type2 == 0) {
        return;
    }
    if (--e->timer == 0) {
        PutObjWork(e);
    }
}
