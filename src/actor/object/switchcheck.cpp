#include "engine/functions.h"
#include "global.h"
#include "actor/object/set43.h"

// The switch test of the set actors.

typedef struct Vars_Switch {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 typeBits;
    /* 64 */ u8 unk_64[0xe];
    /* 72 */ u8 inverted;
} Vars_Switch;

// Tells whether the actor's switch is on: all its type bits are set in the area mask, or, when inverted, not all of
// them.
int switchcheck(Entity *e) {
    if (VARS(Vars_Switch, e)->inverted) {
        if (VARS(Vars_Switch, e)->typeBits != (VARS(Vars_Switch, e)->typeBits & em12_typeMasks[e->areaIndex])) {
            return TRUE;
        }
    } else {
        if (VARS(Vars_Switch, e)->typeBits == (VARS(Vars_Switch, e)->typeBits & em12_typeMasks[e->areaIndex])) {
            return TRUE;
        }
    }
    return FALSE;
}
