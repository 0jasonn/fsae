#include "engine/functions.h"
#include "global.h"

// Offsw actor (module offsw; off switch), set object 0x63: clears an area flag once all its type bits are set.

#include "engine/em12_type_masks.h"
extern const u32 flagBits[];             // indexed by e->type2

// File-local overlay. The word at 0x60 is a type bitmask, not a pointer.
typedef struct Vars_Offsw {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 typeBits; // ParseTypeBits(e->type), tested against em12_typeMasks[e->areaIndex]
} Vars_Offsw;

void offsw_init(Entity *e);
void offsw_move(Entity *e);

static EntityFunc offsw_actions[] = {offsw_init, offsw_move}; // indexed by e->action

// Runs the handler of the current action. (Provisional name.)
void offsw_main(Entity *e) {
    offsw_actions[e->action](e);
}

// Stores the type bits of e->type.
void offsw_init(Entity *e) {
    e->action++;
    VARS(Vars_Offsw, e)->typeBits = ParseTypeBits(e->type);
}

// Waits until the area flags hold all type bits, then clears flag bit type2 and removes itself.
void offsw_move(Entity *e) {
    Vars_Offsw *v;

    v = VARS(Vars_Offsw, e);
    if (v->typeBits != (v->typeBits & em12_typeMasks[e->areaIndex])) {
        return;
    }
    em12_typeMasks[e->areaIndex] = em12_typeMasks[e->areaIndex] & ~flagBits[e->type2];
    PutObjWork(e);
}
