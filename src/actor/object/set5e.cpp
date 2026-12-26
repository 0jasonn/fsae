#include "engine/functions.h"
#include "global.h"
#include "engine/map_state.h"

// Set5e actor (module set5e). Address -> name:
//   0x0205ffd4 Set5e (state table set5e_states, indexed by e->action)
//   0x0205fff0 set5e_init (original name)
//   0x02060050 set5e_move (original name)

extern const EntityFunc set5e_states[]; // state table indexed by e->action

void Set5e(Entity *e) {
    set5e_states[e->action](e);
}

typedef struct Vars_Set5e_init {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ u16 value; // cell value at the start
    /* 7a */ u8 unk_7a[2];
    /* 7c */ u16 *cellPtr; // points at the cell in the background buffer
} Vars_Set5e_init;

void set5e_init(Entity *e) {
    u16 *table;
    s32 cell;
    u32 base;
    Vars_Set5e_init *v = VARS(Vars_Set5e_init, e);
    e->action = 1;
    base = GetBgBuffAdrs(e->layer);
    table = (u16 *)(base + 4);
    cell = ((e->x.HALF.HI - mapState.originX) >> 4) |
           (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
    v->cellPtr = table + cell;
    v->value = table[cell];
}

typedef struct Vars_Set5e {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ u16 lastValue; // value seen at the last check
    /* 7c */ const u16 *valuePtr; // points at the value to compare against
} Vars_Set5e;

void set5e_move(Entity *e) {
    Entity *obj;

    if (VARS(Vars_Set5e, e)->lastValue == *VARS(Vars_Set5e, e)->valuePtr) {
        return;
    }
    if (e->type == 0xe) {
        obj = GetObjWork();
        if (obj != NULL) {
            obj->objKind = 8;
            obj->objId = 4;
            obj->type = 0xff;
            ObjPosCopy(e, obj);
            obj->x.HALF.HI = e->x.HALF.HI;
            obj->y.HALF.HI = e->y.HALF.HI;
            obj->drawFlags.sortPriority = 0;
            RegistObjWork(2, obj);
        }
        PutObjWork(e);
        return;
    }
    obj = GetSetWork(0, e->type, 1);
    if (obj != NULL) {
        ObjPosCopy(e, obj);
    }
    PutObjWork(e);
}
