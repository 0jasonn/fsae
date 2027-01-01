#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set26.h"
#include "engine/map_state.h"

// Actor set26 (module itemget), an item actor: a handler per type2, each with its own table of actions.

void set26_type0(Entity *e);
void set26_type1(Entity *e);
void itemget_type0_init(Entity *e);
void itemget_type0_move(Entity *e);
void itemget_type1_init(Entity *e);
void itemget_type1_move(Entity *e);

static const EntityFunc set26_typeTable[] = {set26_type0, set26_type1}; // indexed by type2
static const EntityFunc set26_type0Table[] = {itemget_type0_init, itemget_type0_move}; // indexed by action
static const EntityFunc set26_type1Table[] = {itemget_type1_init, itemget_type1_move}; // indexed by action
static const u8 itemget_type0_hitbox[] = {0, 6, 0, 0, 0, 0, 5, 7}; // hitbox of the type 0 item

// Dispatcher: runs the handler for the current type2.
void Set26(Entity *e) {
    set26_typeTable[e->type2](e);
}

// Dispatcher: runs the handler for the current action (type 0 items).
void set26_type0(Entity *e) {
    set26_type0Table[e->action](e);
}

// Dispatcher: runs the handler for the current action (type 1 items).
void set26_type1(Entity *e) {
    set26_type1Table[e->action](e);
}

// Init of a type 0 item: advances the action and sets the status, the pose and the hitbox.
void itemget_type0_init(Entity *e) {
    u8 action;

    action = e->action;
    e->action = action + 1;
    e->statusFlags = 0x89;
    e->hurtType = 0x38;
    e->hitType = 0x45;
    e->hitbox = itemget_type0_hitbox;
    e->collisionMask = 0xaa;
}

// Waits for an arrow flying up to hit it (contactFlags 0x95), then sets its area flag bit, rewrites the 2x2 cells under
// it and removes itself.
void itemget_type0_move(Entity *e) {
    int cell;
    int id;

    if (e->contactFlags != 0x95) {
        return;
    }
    if (((e->contactedEntity->direction + 4) & 0x18) != 0) {
        return;
    }
    e->statusFlags &= 0x7f;
    em12_typeMasks[e->areaIndex] |= flagBits[e->type];
    cell = (u16)((((e->x.HALF.HI - 8) - mapState.originX) >> 4) | ((((e->y.HALF.HI - 8) - mapState.originY) >> 4) << 6));
    id = 0x152;
    RewCell(id, cell, e->layer);
    RewCell(id + 1, (cell + 1), e->layer);
    id = 0x154;
    RewCell(id, (cell + 0x40), e->layer);
    RewCell(id + 1, (cell + 0x41), e->layer);
    SoundReqClipped(e, 0x17);
    PutObjWork(e);
}

// Init of a type 1 item: advances the action and stores the type bits of the entity.
void itemget_type1_init(Entity *e) {
    u8 action;

    action = e->action;
    e->action = action + 1;
    VARS(Vars_Set26, e)->typeBits = ParseTypeBits(e->type);
}

// Once the area flags hold all type bits of the item, rewrites the 2x2 cells under it and removes it.
void itemget_type1_move(Entity *e) {
    s32 cell;

    if (VARS(Vars_Set26, e)->typeBits != (VARS(Vars_Set26, e)->typeBits & em12_typeMasks[e->areaIndex])) {
        return;
    }
    cell = (u16)(((e->x.HALF.HI - 8 - mapState.originX) >> 4) | (((e->y.HALF.HI - 8 - mapState.originY) >> 4) << 6));
    RewCell(0x14e, cell, e->layer);
    RewCell(0x14f, cell + 1, e->layer);
    RewCell(0x150, cell + 0x40, e->layer);
    RewCell(0x151, cell + 0x41, e->layer);
    SoundReqClipped(e, 0x17);
    PutObjWork(e);
}
