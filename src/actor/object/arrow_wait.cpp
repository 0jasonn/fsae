#include "engine/functions.h"
#include "global.h"
#include "actor/object/arrow.h"
#include "engine/obj_list.h"

// Arrow wait and flight states and the beam main (modules arrow and beam). Address -> name (original names from the
// debug build):
//   0x020216d0 arrow_wait
//   0x02021714 arrow_kokin
//   0x02021748 Beam (the beam main)

extern const EntityFunc beam_stateTable[];

// Arrow waiting for its timer: animates, and removes the object when the timer runs out.
void arrow_wait(Entity *e) {
    if (e->timer < 0xf) {
        InitAnimationForceUpdate(e, e->animIndex);
    } else {
        UpdateAnimationSingleFrame(e);
    }
    if (e->timer-- == 0) {
        PutObjWork(e);
    }
}

// Arrow in flight after its release: moves, applies gravity 0x2000 and removes itself once grounded.
void arrow_kokin(Entity *e) {
    UpdateAnimationSingleFrame(e);
    MoveDir(e);
    if (UpdateGravity(e, 0x2000) != 0) {
        return;
    }
    PutObjWork(e);
}

// Beam main: same as Arrow but with the beam state table.
void Beam(Entity *e) {
    if (objActionsFrozen == 0) {
        beam_stateTable[e->action](e);
    }
    DrawEntity(e);
}
