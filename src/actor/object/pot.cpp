#include "engine/functions.h"
#include "global.h"
#include "engine/bg_buff.h"
#include "actor/object/pot.h"

// Pot actor (module pot). Address -> name:
//   0x0205e9c0 Pot (state table pot_states, indexed by e->action)
//   0x0205e9dc pot_init

extern const EntityFunc pot_states[]; // state table indexed by e->action

void Pot(Entity *e) {
    pot_states[e->action](e);
}

// pot_init, 0x0205e9dc: sets up the pot (sprite, hitbox, speed, 1 pixel up), remembers the BG cell and state byte
// under it (a 0x4002 cell removes the pot) and marks the cell as occupied (0x4002, state 0x1d).
void pot_init(Entity *e) {
    BG_BUFF_ *bg;
    e->action++;
    e->hitbox = pot_hitbox;
    e->speed = 0x80;
    e->y.HALF.HI -= 1;
    e->unk_1a = 0;
    e->unk_1b = 0xb;
    e->spriteSettings.b0 = 1;
    e->spriteSettings.b6 = 3;
    e->unk_20 = 0xf0;
    InitAnimationForceUpdate(e, 5);
    bg = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
    VARS(Vars_Pot, e)->savedCell = bg->screen[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)];
    if (VARS(Vars_Pot, e)->savedCell == 0x4002) {
        PutObjWork(e);
        return;
    }
    VARS(Vars_Pot, e)->savedCellState = bg->attr[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)];
    bg->screen[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)] = 0x4002;
    bg->attr[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)] = 0x1d;
    func_0208ae30(e);
}
