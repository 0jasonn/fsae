#include "engine/functions.h"
#include "global.h"
#include "engine/bg_buff.h"
#include "actor/object/pot.h"

// Grass throw actor (module grass): the throw action shared with the pots (action 2 of pot_states).

extern const EntityFunc grass_throw_states[]; // state table indexed by e->subAction

// Thrown object: runs the handler of the current subaction.
void grass_throw(Entity *e) {
    grass_throw_states[e->subAction](e);
}

// First step of the throw: sets the hit data of the thrown object and writes the cell saved at the lift (savedCell,
// savedCellState) back to the map.
void grass_throw_init(Entity *e) {
    Vars_Pot *v = VARS(Vars_Pot, e);
    BG_BUFF_ *bg;
    int cell;

    bg = (BG_BUFF_ *)GetBgBuffAdrs(e->layer);
    e->hitbox = grass_hitbox;
    e->statusFlags = 0x89;
    e->hitType = 1;
    e->collisionMask = playerWork[e->type2].entity->collisionMask & 0x55;
    cell = MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI);
    bg->screen[cell] = v->savedCell;
    cell = MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI);
    bg->attr[cell] = v->savedCellState;
    e->subAction = e->subAction + 1;
}
