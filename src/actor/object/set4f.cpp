#include "engine/functions.h"
#include "global.h"

#include "engine/map_state.h"

// Actor set4f: redraws one map cell whenever a byte of the background buffer for that cell changes. set4f_move is in
// set4f_move.cpp.

extern const EntityFunc set4f_states[]; // state table indexed by e->action
extern u16 set4f_rewriteIds[]; // RewCell id per actor type

typedef struct Vars_Set4f {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ u8 lastState; // value of *statePtr last time it changed
    /* 79 */ u8 rewritePending; // set while the cell is being rewritten
    /* 7a */ u16 cell; // cell position from the actor's x/y
    /* 7c */ u8 *statePtr; // byte in the background buffer that drives this actor
} Vars_Set4f;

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
