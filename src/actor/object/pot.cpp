#include "engine/functions.h"
#include "actor/object/setdisp.h"
#include "global.h"
#include "engine/bg_buff.h"
#include "actor/object/pot.h"

// Pot actor (module pot). Address -> name:
//   0x0205e9c0 Pot (state table pot_states, indexed by e->action)
//   0x0205e9dc pot_init
//   0x0205eb34 pot_move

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
    e->carryFlags = 0;
    e->spriteIndex = 0xb;
    e->spriteSettings.draw = 1;
    e->spriteSettings.tileHi = 3;
    e->tileLo = 0xf0;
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
    ResolveCollisionLayer(e);
}

// pot_move, 0x0205eb34: reacts to the kind of the BG cell under the thrown pot. A 0x4002 cell (another pot) removes
// it; a conveyor-like cell 0x4003-0x4006 turns the pot to that direction and pushes it one step if the next cell is
// free, otherwise it restores the cell and shatters (wait 0x20 frames); anything else restores the cell and goes to
// pot_clash, passing the player whose cell kind (0x401a-0x401d) was hit.
void pot_move(Entity *e) {
    BG_BUFF_ *bg;
    u16 kind;
    int dir;
    int index;

    bg = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
    kind = GetCellKindAtEntity(e);
    if (kind != 0x4002) {
        switch (kind) {
        case 0x4003:
        case 0x4004:
        case 0x4005:
        case 0x4006:
            e->direction = (kind - 0x4003) * 8;
            index = e->direction >> 2;
            if (func_02085890(e, pot_moveCheckTable, e->x.HALF.HI + pot_dirOffsets[index],
                              e->y.HALF.HI + pot_dirOffsets[index + 1]) == 0) {
                bg->screen[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)] = VARS(Vars_Pot, e)->savedCell;
                bg->attr[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)] = VARS(Vars_Pot, e)->savedCellState;
                e->timer = 0x20;
                e->action = 3;
                EnqueueSFX(0x22c);
                return;
            }
            bg->screen[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)] = 0x4002;
            return;
        default:
            if (GetActTileAtEntity(e) == 0x43) {
                EffectSet(e, 0, 0);
                return;
            }
            bg->screen[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)] = VARS(Vars_Pot, e)->savedCell;
            bg->attr[MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI)] = VARS(Vars_Pot, e)->savedCellState;
            pot_clash(e, (kind >= 0x401a && kind <= 0x401d) ? playerWork[kind - 0x401a].entity : NULL);
            return;
        }
    } else {
        RegisterCarryEntity(e);
    }
}
