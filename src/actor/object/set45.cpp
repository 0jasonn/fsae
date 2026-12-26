#include "engine/functions.h"
#include "global.h"
#include "actor/object/set45.h"
#include "actor/object/pot.h"

// Set45 family (module set45), 0x0206d3fc .. 0x0206d5c4.
// Address -> name: 0x0206d3fc Set45, 0x0206d418 set45_init, 0x0206d4d0 set45_move,
// 0x0206d530 set45_jigoshori, 0x0206d584 set45_die

void Set45(Entity *e) {
    set45Table[e->action](e);
}

// Set45 family (module set45), 0x0206d418 .. 0x0206d5c4.
// Address -> name: 0x0206d4d0 set45_move, 0x0206d530 set45_jigoshori, 0x0206d584 set45_die

// set45_init, 0x0206d418: starts the actor, rewrites the map cell under it (the id depends on the map layer) and starts
// the animation of its type.
void set45_init(Entity *e) {
    Vars_NemotoCell *v = VARS(Vars_NemotoCell, e);

    e->timer = 0x3c;
    e->spriteSettings.draw = 1;
    e->action = 1;
    v->cell = MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI);
    if ((e->layer >> 14) != 2) {
        RewCell(0x2f, v->cell, 0x4000);
        SetTileIndex(1, v->cell, 0x4000);
    } else {
        RewCell(0x58, v->cell, 0x8000);
        SetTileIndex(1, v->cell, 0x8000);
    }
    InitAnimationForceUpdate(e, e->type & 3);
    EnqueueSFX(0x88);
}

void set45_move(Entity *e) {
    Vars_NemotoCell *v = VARS(Vars_NemotoCell, e);
    int cellResult;

    UpdateAnimationSingleFrame(e);
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    cellResult = GetCellKind(v->cell, e->layer);
    if (cellResult == 0x2f || cellResult == 0x58) {
        e->action = 3;
        e->timer = 0x1e;
        return;
    }
    e->action = 2;
    InitAnimationForceUpdate(e, 4);
}

void set45_jigoshori(Entity *e) {
    Vars_NemotoCell *v = VARS(Vars_NemotoCell, e);

    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) == 0) {
        return;
    }
    if (e->type > 4) {
        e->type = 4;
    }
    RewCell(set45JigoshoriIds[e->type], v->cell, e->layer);
    PutObjWork(e);
}

void set45_die(Entity *e) {
    e->spriteSettings.draw ^= 1;
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    PutObjWork(e);
}
