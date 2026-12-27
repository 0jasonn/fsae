#include "engine/functions.h"
#include "global.h"
#include "actor/object/object_handlers.h"

// Actor set2d: waits for its switch bits, then puffs smoke, spawns an item actor (set 0x21, type type2) and rewrites
// the map cell under it (0x109 + timer).

typedef struct Vars_Set2d {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 typeBits; // ParseTypeBits(e->type), tested against em12_typeMasks[e->areaIndex]
} Vars_Set2d;

// Action 0 reads the type bits; action 1 waits until all are set in the area mask, does the reveal and removes the
// actor.
void Set2d(Entity *e) {
    Entity *child;
    switch (e->action) {
    case 0:
        e->action++;
        VARS(Vars_Set2d, e)->typeBits = ParseTypeBits(e->type);
        break;
    case 1:
        if (VARS(Vars_Set2d, e)->typeBits != (VARS(Vars_Set2d, e)->typeBits & em12_typeMasks[e->areaIndex])) {
            return;
        }
        KemuriSet(e);
        child = GetSetWork(0x21, e->type2, 0);
        if (child != NULL) {
            child->x.WORD = e->x.WORD;
            child->y.WORD = e->y.WORD;
            ResolveCollisionLayer(child);
        }
        RewCell((u16)(e->timer + 0x109), (e->x.HALF.HI >> 4) | ((e->y.HALF.HI >> 4) << 6), e->layer);
        AshimotoCheck(e);
        SoundReq(0x10);
        PutObjWork(e);
        break;
    }
}
