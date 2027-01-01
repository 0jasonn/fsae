#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set19.h"

// Cell watcher (module set19), set object 0x19: sets a flag when the cell under it changes.

void set19_init(Entity *e);
void set19_move(Entity *e);
void set19_wait(Entity *e);

static const EntityFunc set19_stateTable[] = {set19_init, set19_move, set19_wait}; // indexed by e->action

// Dispatcher: runs the handler for the current action.
void Set19(Entity *e) {
    set19_stateTable[e->action](e);
}

// Init: advances the action, stores the BG cell pointer and its value under the entity.
void set19_init(Entity *e) {
    int bg;
    int cell;

    e->action++;
    bg = GetBgBuffAdrs(e->layer);
    cell = ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
    VARS(Vars_Set19, e)->cellPtr = (u16 *)(bg + 4 + cell * 2);
    VARS(Vars_Set19, e)->cellValue = *VARS(Vars_Set19, e)->cellPtr;
}

// Waits until the BG cell changes from the value taken in set19_init, then sets the timer to 15 and advances.
void set19_move(Entity *e) {
    u8 action;

    if (VARS(Vars_Set19, e)->cellValue != *VARS(Vars_Set19, e)->cellPtr) {
        action = e->action;
        e->timer = 0xf;
        e->action = action + 1;
    }
}

// Counts the timer down. At 0 it sets the area mask bits of the type, fires the area's MultiEventSet when type2 is
// set, and removes the entity.
void set19_wait(Entity *e) {
    u8 area;

    if (--e->timer != 0) {
        return;
    }
    area = e->areaIndex;
    em12_typeMasks[area] |= flagBits[e->type];
    if (e->type2 != 0) {
        MultiEventSet((u16 *)GetInfoAdrs(area, e->type2), (u8)areaOrigins[area * 2], (u8)areaOriginsY[area * 2], area);
    }
    PutObjWork(e);
}
