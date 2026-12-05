#include "engine/functions.h"
#include "global.h"
#include "actor/object/frontcheck.h"
#include "actor/object/set49.h"

void searchCell(Entity *e) {
    Vars_Set49 *v = VARS(Vars_Set49, e);
    u16 cell;
    v->foundCell = 0xffff;

    u16 target;
    s16 delta;
    delta = cellDeltaTable[e->type & 3];
    cell = v->cellIndex + delta;
    target = searchTargetTable[((e->type + 2) & 3) + (e->type & 0xc)];
    u16 i;
    for (i = 0; i < 8; i++, cell += delta) {
        if (target == GetCellKind(cell, e->layer)) {
            v->foundCell = cell;
            return;
        }
    }
}
