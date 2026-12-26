#include "engine/functions.h"
#include "engine/irq.h"
#include "engine/player.h"
#include "global.h"

// Functions in this file (original names from the debug build):
//   set6c_init (0x0209de18); set6c_move (0x0209dec0)

void set6c_move(Entity *e);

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

extern const s8 set6cBobOffsets[]; // z offsets of the bobbing cycle (8 frames)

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
