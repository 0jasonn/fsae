#include "engine/functions.h"
#include "global.h"
#include "actor/object/set2c.h"
#include "engine/em12_type_masks.h"

// Set2c actor (module set2c). Address -> name:
//   0x0205a73c Set2c (dispatcher, named here after the other set actors; dsd name Set2c)
//   0x0205a758 set2c_init (original name)
//   0x0205a798 set2c_wait (original name)

extern const EntityFunc set2c_actions[]; // set2c_actions, indexed by e->action
extern const u32 flagBits[]; // flagBits, indexed by e->type

void Set2c(Entity *e) {
    set2c_actions[e->action](e);
}

void set2c_init(Entity *e) {
    e->action++;
    VARS(Vars_Set2c, e)->typeBits = ParseTypeBits(e->type2);
    VARS(Vars_Set2c, e)->flagMask = flagBits[e->type];
    e->subtimer = 0x1e;
}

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
