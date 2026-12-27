#include "engine/functions.h"
#include "global.h"
#include "actor/object/set36.h"
#include "actor/object/set36_actions.h"

// Actor set36: a target cell of the map. When the cell turns into kind 0x4008 (a set3c object was rolled onto it), it
// drops rupees for a while.

extern EntityFunc set36Table[];        // set36Table, indexed by action
extern void setrupee(Entity *e);       // setrupee, 0x0206b4dc (setrupee.cpp)

// Set36, 0x0206b34c: runs the state function for the current action.
void Set36(Entity *e) {
    set36Table[e->action](e);
}

// set36_init (0x0206b368): snaps the actor to the middle of its map cell, remembers the cell index and starts the
// animation of its type.
void set36_init(Entity *e) {
    Vars_Set36 *v = VARS(Vars_Set36, e);
    e->action = 1;
    e->spriteSettings.draw = 1;
    e->drawFlags.sortPriority = 0;
    e->x.HALF.HI = (e->x.HALF.HI & 0x3f0) + 8;
    e->y.HALF.HI = (e->y.HALF.HI & 0x3f0) + 8;
    v->mapPos = ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
    SetTileIndex(0x4000, v->mapPos, e->layer);
    InitAnimationForceUpdate(e, e->type);
}

// set36_move, 0x0206b404: waits until the cell turns into kind 0x4008, then starts set36_fever for 60 frames.
void set36_move(Entity *e) {
    Vars_Set36 *v = VARS(Vars_Set36, e);
    if (GetCellKind(v->mapPos, e->layer) != 0x4008) {
        return;
    }
    SetTileIndex(0x4000, v->mapPos, e->layer);
    e->action = 2;
    v->repeatCount = 0;
    v->unk_7a = 0;
    v->timer = 0x3c;
    EnqueueSFX(0x98);
}

extern void setrupee(Entity *e); // 0x0206b4dc (setrupee.cpp)

// set36_fever (0x0206b460): drops a rupee every 8 frames while the timer runs, then repeats the blink count.
void set36_fever(Entity *e) {
    Vars_Set36 *v = VARS(Vars_Set36, e);

    if (v->timer != 0) {
        v->timer--;
        if ((v->timer & 7) == 0) {
            setrupee(e);
        }
        UpdateAnimationSingleFrame(e);
        return;
    }
    if (v->repeatCount != 0) {
        v->repeatCount--;
        v->timer = 0x20;
        return;
    }
    // The ROM carries this second test of the same count (it can never be true after the first).
    if (v->repeatCount != 0) {
        v->repeatCount = 4;
        v->timer = 0x20;
        return;
    }
    e->action = 1;
    InitAnimationForceUpdate(e, e->type);
}
