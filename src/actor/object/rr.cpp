#include "engine/functions.h"
#include "global.h"
#include "game/area_origin.h"

// Rupee rush actor (module rr), set object 0x64: once its switch flags are set, makes rupees appear one after the other
// at a list of places.

#include "engine/em12_type_masks.h"
extern const u32 flagBits[];                  // indexed by e->type2

void setRupee(Entity *e, u16 x, u16 y);

// File-local overlay of the rupee rush fields.
typedef struct Vars_Rr {
    /* 00 */ u8 unk_00[0x16];
    /* 16 */ u8 spawnLife;       // copied to the spawned object's timer by setRupee
    /* 17 */ u8 unk_17[0x60 - 0x17];
    /* 60 */ u32 typeBits;       // ParseTypeBits(e->type), tested against em12_typeMasks[e->areaIndex]
    /* 64 */ const u8 *cursor;   // walks (x, y) byte pairs from GetInfoAdrs(), 0xff ends the list
    /* 68 */ u8 kindIndex;       // (type2 >> 5) & 7, indexes setRupee_kindTable
    /* 69 */ u8 unk_69;
    /* 6a */ u16 layer;          // 0x4000 or 0x8000, copied to the spawned object's layer
} Vars_Rr;

void rr_init(Entity *e);
void rr_wait(Entity *e);
void rr_move(Entity *e);

static EntityFunc rr_actions[] = {rr_init, rr_wait, rr_move}; // indexed by e->action
static u8 setRupee_kindTable[] = {1, 2, 3, 6, 8, 9, 13, 0}; // indexed by the kind index

// Runs the handler of the current action. (Provisional name.)
void rr_main(Entity *e) {
    rr_actions[e->action](e);
}

// Reads the settings packed into the object (place list, interval, rupee lifetime, kind, layer and flag bit).
void rr_init(Entity *e) {
    Vars_Rr *v;
    u16 layer;

    v = VARS(Vars_Rr, e);
    e->action++;
    v->typeBits = ParseTypeBits(e->type);
    v->cursor = GetInfoAdrs(e->areaIndex, e->timer);
    v->layer = (e->x.HALF.HI >> 8) & 1;
    e->subtimer = (u8)e->x.HALF.HI;
    v->spawnLife = (u8)e->y.HALF.HI;
    v->kindIndex = (e->type2 >> 5) & 7;
    e->type2 = e->type2 & 0x1f;
    layer = 0x4000;
    if (v->layer != 0) {
        layer = 0x8000;
    }
    v->layer = layer;
}

// Waits until the area flags hold all type bits, then starts the interval timer.
void rr_wait(Entity *e) {
    Vars_Rr *v;

    v = VARS(Vars_Rr, e);
    if (v->typeBits == (v->typeBits & em12_typeMasks[e->areaIndex])) {
        e->action++;
        e->timer = e->subtimer;
    }
}

// Every subtimer frames creates a rupee at the next place; at the end of the list sets flag bit type2 and removes
// itself.
void rr_move(Entity *e) {
    Vars_Rr *v;
    u16 x;
    u16 y;

    v = VARS(Vars_Rr, e);
    if (*v->cursor == 0xff) {
        em12_typeMasks[e->areaIndex] |= flagBits[e->type2];
        PutObjWork(e);
        return;
    }
    if (--e->timer != 0) {
        return;
    }
    e->timer = e->subtimer;
    x = (u16)((v->cursor[0] << 4 | 8) + areaOrigins[e->areaIndex * 2]);
    y = (u16)((v->cursor[1] << 4 | 8) + areaOriginsY[e->areaIndex * 2]);
    setRupee(e, x, y);
    v->cursor += 2;
}

// Spawns one rupee object at (x, y) for the rupee rush entity e.
void setRupee(Entity *e, u16 x, u16 y) {
    Vars_Rr *v;
    Entity *spawn;

    v = VARS(Vars_Rr, e);
    spawn = GetSetWork(0, setRupee_kindTable[v->kindIndex], 1);
    if (spawn == NULL) {
        return;
    }
    spawn->x.HALF.HI = x;
    spawn->y.HALF.HI = y;
    spawn->timer = v->spawnLife;
    spawn->layer = v->layer;
    KemuriSet(spawn);
}
