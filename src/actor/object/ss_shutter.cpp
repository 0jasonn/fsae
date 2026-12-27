#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"

// Actor shutter_set: watches the collision of one cell and runs an event list when it changes.

extern EntityFunc ss_actions[]; // state table indexed by e->action

// Runs the handler of the current action.
void shutter_set(Entity *e) {
    ss_actions[e->action](e);
}

// The cell index is written x term first; mwcc then puts the shifted y term on the left in the output.

// Shutter fields past the shared header
typedef struct Vars_Shutter {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 linkWord; // type of the linked actor, low byte is passed to GetInfoAdrs
} Vars_Shutter;

#define SHUTTER_CELL(e) \
    ((u16)(((((e)->x.HALF.HI - mapState.originX) >> 4) | ((((e)->y.HALF.HI - mapState.originY) >> 4) << 6))))

// Remembers the collision value of the actor's cell.
void ss_init(Entity *e) {
    e->action = 1;
    e->subtimer = GetCollisionData(SHUTTER_CELL(e), e->layer);
}

// When the cell's collision changes, picks an event list (type2 for the value 0xf, else timer) and goes on to ss_wait.
void ss_check(Entity *e) {
    Vars_Shutter *v = VARS(Vars_Shutter, e);
    int state = GetCollisionData(SHUTTER_CELL(e), e->layer);
    u32 link;

    if (e->subtimer == state) {
        return;
    }
    link = state == 0xf ? e->type2 : e->timer;
    e->action = 2;
    e->unk_16 = 0;
    v->linkWord = link;
}

// After 256 frames remembers the new collision value and runs the picked event list.
void ss_wait(Entity *e) {
    Vars_Shutter *v = VARS(Vars_Shutter, e);
    u8 area;

    e->unk_16 = e->unk_16 - 1;
    if (e->unk_16 != 0) {
        return;
    }
    e->action = 1;
    e->subtimer = GetCollisionData(SHUTTER_CELL(e), e->layer);
    area = e->areaIndex;
    MultiEventSet((u16 *)GetInfoAdrs(area, (u8)v->linkWord), (u8)areaOrigins[area * 2],
                  (u8)areaOriginsY[area * 2], area);
}
