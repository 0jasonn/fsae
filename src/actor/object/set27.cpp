#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "actor/object/setcommon.h"
#include "actor/object/race_item_actions.h"

// Actor set27: race_item (type 0) hands out an item once its race flag is set; shutter_set (type 3) watches the
// collision of one cell and runs an event list when it changes.

void shutter_set(Entity *e);
void ss_init(Entity *e);
void ss_check(Entity *e);
void ss_wait(Entity *e);

static u32 race_item_groupMasks[] = {0xf, 0xf0, 0xf00, 0xf000}; // mask of the type bits of each group of four
static u8 race_item_itemByCount[] = {8, 6, 3, 2, 1}; // item id by number of bits collected in the group
static EntityFunc race_item_typeActions[] = {race_item, PutObjWork, PutObjWork, shutter_set}; // handler per item type
static EntityFunc ss_actions[] = {ss_init, ss_check, ss_wait}; // indexed by action

// Runs the handler of the item's type (race_item_typeActions).
void race_item_dispatch(Entity *e) {
    race_item_typeActions[e->type](e);
}

// Once the race flag of its type is set, records the item as taken, shows the smoke and gives the item whose id
// depends on how many items of its group were taken so far.
void race_item(Entity *e) {
    u8 group;

    e->action = 1;
    if ((em12_typeMasks[0] & (1 << e->type2)) == 0) {
        return;
    }
    em12_typeMasks[4] |= 1 << e->type2;
    KemuriSet(e);
    group = (u32)e->type2 >> 2;
    ItemSet(e, race_item_itemByCount[CountBits(em12_typeMasks[4] & race_item_groupMasks[group])]);
    PutObjWork(e);
}

// shutter_set: runs the handler of the current action.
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
