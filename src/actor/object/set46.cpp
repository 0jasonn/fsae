#include "engine/functions.h"
#include "global.h"
#include "actor/object/set46.h"

// Actor set46: a handler per type; set_pos puts the actor at a fixed position of its type.

// Runs the handler of its type.
void Set46(Entity *e) {
    set46Table[e->type](e);
}

// Moves the actor to the position of its type in set46PosTable.
void set_pos(Entity *e) {
    e->x.HALF.HI = set46PosTable[e->type * 2];
    e->y.HALF.HI = set46PosTable[e->type * 2 + 1];
}
