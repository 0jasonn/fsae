#include "engine/functions.h"
#include "global.h"
#include "actor/object/set45.h"
#include "actor/object/pot.h"

// Actor set45: a temporary object on a map cell. It rewrites the cell and, after 60 frames, either blinks away or ends
// with the cell of its type.

static const EntityFunc set45_actions[] = {set45_init, set45_move, set45_jigoshori, set45_die}; // indexed by action
static const u16 set45_cellByType[] = {27, 30, 28, 29, 31}; // cell written at the end, per type

// Animations: frame index, duration, flip and frame bits of every step; bit 0x80 ends the list and is followed by the
// number of bytes to go back.
static const u8 set45_anim0[] = {11, 3, 0, 0, 0, 3, 0, 0, 1, 3, 0, 0, 3, 4, 0, 0, 4, 4, 0, 0x80, 8, 0};
static const u8 set45_anim1[] = {11, 3, 0, 0, 0, 3, 0, 0, 1, 3, 0, 0, 9, 4, 0, 0, 10, 4, 0, 0x80, 8, 0};
static const u8 set45_anim2[] = {11, 3, 0, 0, 0, 3, 0, 0, 1, 3, 0, 0, 5, 4, 0, 0, 6, 4, 0, 0x80, 8, 0};
static const u8 set45_anim3[] = {11, 3, 0, 0, 0, 3, 0, 0, 1, 3, 0, 0, 7, 4, 0, 0, 8, 4, 0, 0x80, 8, 0};
static const u8 set45_anim4[] = {1, 3, 0, 0, 0, 3, 0, 0, 11, 3, 0, 0, 11, 3, 0, 0x80};
extern const u8 *const set45_anims[] = {set45_anim0, set45_anim1, set45_anim2, set45_anim3, set45_anim4};

// Runs the handler of the current action.
void Set45(Entity *e) {
    set45_actions[e->action](e);
}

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

// After 60 frames: if the cell is still as written, blinks out (set45_die), else starts the end animation.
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

// Waits for the end animation (jigo shori: clearing up), writes the cell of the type and removes the actor.
void set45_jigoshori(Entity *e) {
    Vars_NemotoCell *v = VARS(Vars_NemotoCell, e);

    UpdateAnimationSingleFrame(e);
    if ((e->frame & 0x80) == 0) {
        return;
    }
    if (e->type > 4) {
        e->type = 4;
    }
    RewCell(set45_cellByType[e->type], v->cell, e->layer);
    PutObjWork(e);
}

// Blinks until the timer ends, then removes the actor.
void set45_die(Entity *e) {
    e->spriteSettings.draw ^= 1;
    e->timer--;
    if (e->timer != 0) {
        return;
    }
    PutObjWork(e);
}
