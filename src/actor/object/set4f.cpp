#include "engine/functions.h"
#include "global.h"
#include "engine/map_state.h"
#include "actor/object/set4f_actions.h"

// Actor set4f: redraws one map cell whenever a byte of the background buffer for that cell changes.

typedef struct Vars_Set4f {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ u8 lastState; // value of *statePtr last time it changed
    /* 79 */ u8 rewritePending; // set while the cell is being rewritten
    /* 7a */ u16 cell; // cell position from the actor's x/y
    /* 7c */ u8 *statePtr; // byte in the background buffer that drives this actor
} Vars_Set4f;

void set4f_init(Entity *e);
void set4f_wait(Entity *e);

static const EntityFunc set4f_states[] = {set4f_init, set4f_wait, set4f_move}; // indexed by e->action
static const u16 set4f_rewriteIds[] = {27, 30, 28, 29, 31}; // cell id written by type

// Runs the handler of the current action.
void Set4f(Entity *e) {
    set4f_states[e->action](e);
}

// Finds its map cell and the byte of the background buffer that it watches.
void set4f_init(Entity *e) {
    Vars_Set4f *v = VARS(Vars_Set4f, e);
    s32 base;

    e->action = 1;
    base = GetBgBuffAdrs(e->layer);
    v->cell = (u16)(((e->x.HALF.HI - mapState.originX) >> 4) |
                    (((e->y.HALF.HI - mapState.originY) >> 4) << 6));
    v->statePtr = (u8 *)(base + 4 + 0x2000 + v->cell);
}

// Waits for the watched byte to become nonzero, then starts set4f_move.
void set4f_wait(Entity *e) {
    Vars_Set4f *v = VARS(Vars_Set4f, e);
    u8 state = *v->statePtr;

    if (state != 0) {
        v->lastState = state;
        e->action = 2;
    }
}

// Removes the actor once its cell has become kind 1; otherwise rewrites the cell whenever the watched state byte
// changes and waits for it to settle again.
void set4f_move(Entity *e) {
    Vars_Set4f *v = VARS(Vars_Set4f, e);

    if (GetCellKind(v->cell, e->layer) == 1) {
        if ((e->layer >> 14) != 2) {
            SetCellKind(0x2f, v->cell, e->layer);
        } else {
            SetCellKind(0x58, v->cell, e->layer);
        }
        PutObjWork(e);
        return;
    }
    if (v->rewritePending) {
        if (*v->statePtr != 0) {
            v->rewritePending = 0;
        }
        return;
    }
    if (v->lastState == *v->statePtr) {
        return;
    }
    v->rewritePending = 1;
    RewCell(set4f_rewriteIds[e->type], v->cell, e->layer);
}
