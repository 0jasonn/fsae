#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set18.h"
#include "actor/object/pot.h"
#include "engine/bg_buff.h"

// Cell switch (module set18), set object 0x18: sets a flag when the cell under it shows tile 0x10e.

void set18_init(Entity *e);
void set18_wait(Entity *e);
void set18_move(Entity *e);

static EntityFunc set18_stateTable[] = {set18_init, set18_wait, set18_move}; // indexed by e->action

// Dispatcher: runs the handler for the current action.
void Set18(Entity *e) {
    set18_stateTable[e->action](e);
}

// set18_init, 0x02065650. Remembers the BG cell under the actor; bit 7 of the type marks an actor that waits for
// the flags named by type2 (kept in subtimer / typeBits), the low bits stay as the type.
void set18_init(Entity *e) {
    e->action++;
    u8 *bg = (u8 *)GetBgBuffAdrs(e->layer);
    VARS(Vars_Set18, e)->cellPtr = (u16 *)(bg + 4 + MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI) * 2);
    e->subtimer = e->type & 0x80;
    e->type &= 0x1f;
    VARS(Vars_Set18, e)->typeBits = e->subtimer ? ParseTypeBits(e->type2) : 0;
}

// Waits for the BG cell under the entity to show tile 0x10e, then sets its type bits in the area mask. Starts the
// timer, or removes the entity when the timer is 0.
void set18_wait(Entity *e) {
    BG_BUFF_ *bg;
    u16 cellValue;
    u16 tile;

    bg = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
    cellValue = *VARS(Vars_Set18, e)->cellPtr;
    tile = bg->cellMap[cellValue];
    if (tile != 0x10e) {
        return;
    }
    em12_typeMasks[e->areaIndex] |= flagBits[e->type];
    if (e->timer != 0) {
        e->action++;
        VARS(Vars_Set18, e)->frameTimer = e->timer * 30;
    } else {
        PutObjWork(e);
    }
}

// Removes the entity once its type bits are all set in the area mask. Otherwise counts down the frame timer, then
// clears the cell (RewCell 0x10d) and clears the type bits from the area mask.
void set18_move(Entity *e) {
    int cell;
    int dy;
    int dx;

    if (e->subtimer != 0) {
        if (VARS(Vars_Set18, e)->typeBits == (VARS(Vars_Set18, e)->typeBits & em12_typeMasks[e->areaIndex])) {
            PutObjWork(e);
            return;
        }
    }
    if (--VARS(Vars_Set18, e)->frameTimer != 0) {
        return;
    }
    dy = e->y.HALF.HI - mapState.originY;
    dx = e->x.HALF.HI - mapState.originX;
    cell = (dx >> 4) | ((dy >> 4) << 6);
    RewCell(0x10d, (u16)cell, e->layer);
    em12_typeMasks[e->areaIndex] &= ~flagBits[e->type];
    e->action--;
}
