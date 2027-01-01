#include "engine/functions.h"
#include "global.h"
#include "actor/object/set2c.h"
#include "engine/em12_type_masks.h"

// Actor set2c: invisible switch logic. It drives the area mask bit of type as the inverse of "all bits of type2 are
// set".

extern const u32 flagBits[]; // flagBits, indexed by e->type

void set2c_init(Entity *e);
void set2c_wait(Entity *e);

static EntityFunc set2c_actions[] = {set2c_init, set2c_wait}; // indexed by e->action

// Runs the handler of the current action. (Provisional name.)
void Set2c(Entity *e) {
    set2c_actions[e->action](e);
}

// Reads the input bits (type2) and the output bit (type), and starts a delay of 30 frames.
void set2c_init(Entity *e) {
    e->action++;
    VARS(Vars_Set2c, e)->typeBits = ParseTypeBits(e->type2);
    VARS(Vars_Set2c, e)->flagMask = flagBits[e->type];
    e->subtimer = 0x1e;
}

// After the delay, clears the output bit while all input bits are set and sets it otherwise; with timer 0 it removes
// itself after setting it.
void set2c_wait(Entity *e) {
    u8 areaIndex;
    if (e->subtimer != 0) {
        e->subtimer--;
        return;
    }
    areaIndex = e->areaIndex;
    if (VARS(Vars_Set2c, e)->typeBits == (VARS(Vars_Set2c, e)->typeBits & em12_typeMasks[areaIndex])) {
        em12_typeMasks[areaIndex] &= ~VARS(Vars_Set2c, e)->flagMask;
        return;
    }
    em12_typeMasks[areaIndex] |= VARS(Vars_Set2c, e)->flagMask;
    if (e->timer != 0) {
        return;
    }
    PutObjWork(e);
}
