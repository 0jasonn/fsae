#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set22.h"

// Actor set22: runs a spawn script of the area (setinfo). It reads one command whenever its frame timer ends, and can
// pause for switch bits of the area or for a set time and a nearby target.

void set22_init(Entity *e);
void set22_move(Entity *e);
void set22_wait(Entity *e);

static const EntityFunc set22_stateTable[] = {set22_init, set22_move, set22_wait}; // indexed by e->action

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

// With type bits: goes back to set22_move once all of them are set in the area mask. Without: counts waitTimer down,
// then goes back when FindTargetInRange finds a target within cellX and cellY.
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
