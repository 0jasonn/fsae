#include "engine/functions.h"
#include "global.h"

// Set08 actor (module set08). Address -> name:
//   0x02061be8 Set08 (original name)
//   0x02061c04 set08_init, 0x02061c64 set08_wait, 0x02061cb4 set08_open, 0x02061cf4 set08_move (original names)

typedef struct Vars_Set08 {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 typeBits; // bits from ParseTypeBits(type), tested against em12_typeMasks[areaIndex]
    /* 64 */ u8 unk_64[0x14];
    /* 78 */ u16 cell; // door cell, computed from the position relative to the scroll
} Vars_Set08;

#include "engine/map_state.h"
extern const EntityFunc set08_actions[]; // indexed by e->action
#include "engine/em12_type_masks.h"
#include "actor/object/door.h"

void doorCheck(Entity *e);
void rewHalf(Entity *e);
void set6b_rewDoor(Entity *e);

void Set08(Entity *e) {
    set08_actions[e->action](e);
}

void set08_init(Entity *e) {
    e->action = 1;
    e->timer = 0x18;
    VARS(Vars_Set08, e)->typeBits = ParseTypeBits(e->type);
    VARS(Vars_Set08, e)->cell = ((e->x.HALF.HI - mapState.originX) >> 4) |
                                (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
    doorCheck(e);
}

void set08_wait(Entity *e) {
    u32 bits;

    if (e->type2 & 0x80) {
        e->action = 2;
        srchDoor(e);
        return;
    }
    bits = VARS(Vars_Set08, e)->typeBits;
    if (bits != (bits & em12_typeMasks[e->areaIndex])) {
        return;
    }
    e->action = 2;
    srchDoor(e);
}

void set08_open(Entity *e) {
    e->timer--;
    if (e->timer == 0) {
        e->action = 3;
        return;
    }
    if (e->timer != 0xc) {
        return;
    }
    rewHalf(e);
    SoundReqClipped(e, 0x11);
}

void set08_move(Entity *e) {
    set6b_rewDoor(e);
    PutObjWork(e);
}

// srchDoor, 0x02061d0c: looks for one of the four door cells of the kind in type2 along the 8 cells that start three
// steps from the cell of the object, and stores the cell found (0xffff when none)
void srchDoor(Entity *e) {
    u8 kind;
    u16 cell;
    u16 i;
    s16 step;
    const SrchEntry *entry;
    VARS(Vars_Door, e)->foundCell = 0xffff;
    kind = e->type2 & 7;
    if (kind >= 4) {
        return;
    }
    cell = VARS(Vars_Door, e)->cell;
    step = cellDeltaTable[kind];
    entry = &door_searchCellKinds[kind];
    cell += step * 3;
    for (i = 0; i < 8; i++) {
        int found = GetCellKind(cell, e->layer);
        if (entry->first == found || entry->second == found || entry->third == found || entry->fourth == found) {
            VARS(Vars_Door, e)->foundCell = cell;
            return;
        }
        cell += step;
    }
}
