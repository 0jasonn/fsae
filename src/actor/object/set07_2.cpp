#include "engine/functions.h"
#include "global.h"
#include "engine/map_state.h"
#include "actor/object/set07.h"

// Set07 actor, moving unit (module set07). Address -> name:
//   0x020617e4 set07_move (original name)
//   0x02061818 writeCell (original name)

void set07_move(Entity *e) {
    MoveDir(e);
    func_02085d78(e);
    e->timer--;
    if (e->timer == 0) {
        writeCell(e);
    }
}

// The cell position goes through an int parameter in the block arms (the ROM narrows it again at each call)
static inline void SetCell(Entity *e, u16 id, int pos) {
    RewCell(id, pos, e->layer);
}

// writeCell (0x02061818): writes the cells of the block back to the map at the position it reached and frees the object
void writeCell(Entity *e) {
    u16 cell;

    cell = (((e->x.HALF.HI - (u16)(e->type << 3) - mapState.originX) >> 4) |
                 ((e->y.HALF.HI - (u16)(e->type << 3) - mapState.originY) >> 4 << 6));
    switch (e->type) {
    case 1:
        SetCell(e, VARS(Vars_Set07, e)->cellId, cell);
        SetCell(e, 0x140, cell + 1);
        SetCell(e, 0x141, cell + 0x40);
        SetCell(e, 0x142, cell + 0x41);
        break;
    case 2:
        SetCell(e, VARS(Vars_Set07, e)->cellId, cell);
        SetCell(e, 0x143, cell + 1);
        SetCell(e, 0x140, cell + 2);
        SetCell(e, 0x145, cell + 0x40);
        SetCell(e, 0x147, cell + 0x41);
        SetCell(e, 0x146, cell + 0x42);
        SetCell(e, 0x141, cell + 0x80);
        SetCell(e, 0x144, cell + 0x81);
        SetCell(e, 0x142, cell + 0x82);
        break;
    case 3:
        SetCell(e, VARS(Vars_Set07, e)->cellId, cell);
        SetCell(e, 0x143, cell + 1);
        SetCell(e, 0x143, cell + 2);
        SetCell(e, 0x140, cell + 3);
        SetCell(e, 0x145, cell + 0x40);
        SetCell(e, 0x147, cell + 0x41);
        SetCell(e, 0x147, cell + 0x42);
        SetCell(e, 0x146, cell + 0x43);
        SetCell(e, 0x145, cell + 0x80);
        SetCell(e, 0x147, cell + 0x81);
        SetCell(e, 0x147, cell + 0x82);
        SetCell(e, 0x146, cell + 0x83);
        SetCell(e, 0x141, cell + 0xc0);
        SetCell(e, 0x144, cell + 0xc1);
        SetCell(e, 0x144, cell + 0xc2);
        SetCell(e, 0x142, cell + 0xc3);
        break;
    default:
        if (HandleTileHazard(e) != 0) {
            return;
        }
        RewCell(0x136, cell, e->layer);
        break;
    }
    PutObjWork(e);
}

// Set07 actor, cell helper (module set07). Address -> name:
//   0x02061b88 blockRewCell (original name)

void blockRewCell(u16 cell, Entity *e) {
    if ((e->layer >> 14) != 2) {
        if (e->direction & 8) {
            RewCell(0x51, cell, e->layer);
        } else {
            RewCell(0x50, cell, e->layer);
        }
    } else {
        if (e->direction & 8) {
            RewCell(0x7a, cell, e->layer);
        } else {
            RewCell(0x79, cell, e->layer);
        }
    }
}
