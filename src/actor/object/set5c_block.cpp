#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "actor/object/set5c_2.h"
#include "actor/enemy/rewcell_one.h"
#include "actor/enemy/rewcell_back.h"
#include "engine/em12_type_masks.h"
#include "engine/scene_slot.h"

// Set5c actor, the block that appears and vanishes with the area mask (module set5c). Address -> name:
//   0x0205f9b8 Set5c (state table set5c_states, indexed by e->action)
//   0x0205f9d4 set5c_init (name from symbols.txt)
//   0x0205fa50 set5c_block_set (name from symbols.txt)
//   0x0205fa8c set5c_appear (name from symbols.txt)
//   0x0205fadc set5c_vanish (original name)
//   0x0205fb38 set5c_update (per-frame update: event check, state table, zelda_disp)
//   0x0205fb68 set5c_event_check (name from symbols.txt)

// Actor fields past the shared header
typedef struct Vars_Set5c {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 typeMask; // ParseTypeBits(type), tested against em12_typeMasks[area]
    /* 64 */ u32 typeMask2; // ParseTypeBits(type2), tested by set5c_vanish
    /* 68 */ s32 cell; // cell index of the actor's position, written back by set5c_vanish
} Vars_Set5c;

extern const EntityFunc set5c_states[]; // state table indexed by e->action

void set5c_block_set(Entity *e);

void Set5c(Entity *e) {
    set5c_states[e->action](e);
}

void set5c_init(Entity *e) {
    Vars_Set5c *v = VARS(Vars_Set5c, e);

    e->action = e->action + 1;
    v->typeMask = ParseTypeBits(e->type);
    v->typeMask2 = ParseTypeBits(e->type2);
    v->cell = MAP_CELL_INDEX(e->x.HALF.HI, e->y.HALF.HI);
    if (e->type != 0xff) {
        return;
    }
    set5c_block_set(e);
    e->action = 2;
}

void set5c_block_set(Entity *e) {
    Vars_Set5c *v = VARS(Vars_Set5c, e);

    if (func_0208583c()) {
        KemuriSet(e);
    }
    RewCellOne(0x136, (u16)v->cell, e->layer);
}

void set5c_appear(Entity *e) {
    Vars_Set5c *v = VARS(Vars_Set5c, e);

    if (v->typeMask != (v->typeMask & em12_typeMasks[e->areaIndex])) {
        return;
    }
    set5c_block_set(e);
    e->action = e->action + 1;
    if (e->type2 != 0xff) {
        return;
    }
    PutObjWork(e);
}

// Removes the actor from its cell once its area mask says the cell is clear, then
// releases the work slot.
void set5c_vanish(Entity *e) {
    u32 value = VARS(Vars_Set5c, e)->typeMask2;
    u32 mask;

    mask = em12_typeMasks[e->areaIndex];
    if (value != (value & mask)) {
        return;
    }
    if (((int (*)(Entity *))func_0208583c)(e) != 0) {
        KemuriSet(e);
    }
    RewCellBack((u16)VARS(Vars_Set5c, e)->cell, e->layer);
    PutObjWork(e);
}

void set5c_update(Entity *e) {
    set5c_event_check(e);
    data_020d9028[e->action](e);
    zelda_disp(e);
}

void set5c_event_check(Entity *e) {
    NPC_WORK_ *npc = (NPC_WORK_ *)e->linkedEntity; // the NPC slot that controls the actor

    if (e->action == 0 || npc->scriptArg == 0) {
        return;
    }
    e->action = npc->scriptArg;
    e->subAction = 0;
    npc->scriptArg = 0;
    npc->waitFlag = 1;
}
