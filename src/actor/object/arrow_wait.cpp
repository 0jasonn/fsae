#include "engine/functions.h"
#include "global.h"
#include "actor/object/arrow.h"
#include "engine/obj_list.h"

// Arrow states after the flight (stuck, knocked back) and the main function of the sword beam.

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

// Arrow knocked back by what it hit (kokin = clink): flies backwards and falls (gravity 0x2000); removed once it comes
// to rest.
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
