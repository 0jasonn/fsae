#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set22.h"

// Set22 actor (module set22). Address -> name:
//   0x02065e94 Set22 (dispatcher)
//   0x02065eb0 set22_init
//   0x02065f5c set22_move
//   0x02065f94 set22_wait

// Dispatcher: runs the handler for the current action.
void Set22(Entity *e) {
    set22_stateTable[e->action](e);
}

// set22_init, 0x02065eb0: snaps the actor to the world position of its map cell (area origin plus the cell offset),
// keeps the in-cell position, loads the command stream and starts the first action.
void set22_init(Entity *e) {
    Vars_Set22 *v = VARS(Vars_Set22, e);
    int x = e->x.HALF.HI;
    v->cellX = (x & 0x3f) * 8 + 8;
    e->x.HALF.HI = areaOrigins[e->areaIndex * 2] + ((x & 0xfc0) >> 2) + v->cellX;
    int y = e->y.HALF.HI;
    v->cellY = (y & 0x3f) * 8 + 8;
    e->y.HALF.HI = areaOriginsY[e->areaIndex * 2] + ((y & 0xfc0) >> 2) + v->cellY;
    v->scriptPtr = (u16 *)GetInfoAdrs(e->areaIndex, e->type);
    v->typeBits = 0;
    e->action++;
    v->frameTimer = 1;
    ResolveCollisionLayer(e);
}

// Counts the frame timer down and reads the next script command when it reaches 0.
void set22_move(Entity *e) {
    if (--VARS(Vars_Set22, e)->frameTimer != 0) {
        return;
    }
    VARS(Vars_Set22, e)->frameTimer = e->timer;
    VARS(Vars_Set22, e)->scriptPtr = setinfo(e, VARS(Vars_Set22, e)->scriptPtr);
}

// Waits for the type bits to show up in the area mask, then advances. Without type bits it counts the wait timer
// down and advances when no entity is found at the cell.
void set22_wait(Entity *e) {
    if (VARS(Vars_Set22, e)->typeBits != 0) {
        if (VARS(Vars_Set22, e)->typeBits != (VARS(Vars_Set22, e)->typeBits & em12_typeMasks[e->areaIndex])) {
            return;
        }
        VARS(Vars_Set22, e)->typeBits = 0;
        e->action--;
        VARS(Vars_Set22, e)->frameTimer = e->timer;
        return;
    }
    if (VARS(Vars_Set22, e)->waitTimer != 0) {
        VARS(Vars_Set22, e)->waitTimer--;
        return;
    }
    if (FindTargetInRange(e, VARS(Vars_Set22, e)->cellX, VARS(Vars_Set22, e)->cellY) != 0) {
        e->action--;
        VARS(Vars_Set22, e)->frameTimer = e->timer;
    }
}
