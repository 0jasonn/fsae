#include "engine/functions.h"
#include "global.h"
#include "actor/object/set2f.h"
#include "actor/object/object_handlers.h"
#include "engine/em12_type_masks.h"

// Set2f actor (module set2f). Address -> name:
//   0x0205aed8 Set2f (original name)
//   0x0205af04 set2f_init (original name)
//   0x0205afac set2f_move (original name)
//   0x0205b024 rewlever (original name)

extern const EntityFunc set2f_actions[]; // set2f_actions, indexed by e->action
extern const u8 data_020d8a54[];         // hitbox of the lever
extern const u32 flagBits[];             // flagBits, indexed by e->type

void rewlever(Entity *e);

void Set2f(Entity *e) {
    if (e->iframes == 0) {
        VARS(Vars_Set2f, e)->triggered = 0;
    }
    set2f_actions[e->action](e);
}

void set2f_init(Entity *e) {
    e->action++;
    e->statusFlags = 0x89;
    e->hitType = 0x39;
    e->collisionMask = 0x20aa;
    e->hurtType = 0x3f;
    e->hitbox = data_020d8a54;
    if (e->type2 == 0) {
        if ((em12_typeMasks[e->areaIndex] & flagBits[e->type]) != 0) {
            e->type2 = 1;
        } else {
            e->type2 = 0;
        }
    } else {
        em12_typeMasks[e->areaIndex] |= flagBits[e->type];
    }
    rewlever(e);
}

void set2f_move(Entity *e) {
    if ((e->contactFlags & 0x80) == 0) {
        return;
    }
    if (VARS(Vars_Set2f, e)->triggered != 0) {
        return;
    }
    VARS(Vars_Set2f, e)->triggered = 1;
    e->type2 = e->type2 ^ 1;
    e->iframes = 0xe8;
    rewlever(e);
    em12_typeMasks[e->areaIndex] ^= flagBits[e->type];
    SoundReqClipped(e, 0x17);
}

void rewlever(Entity *e) {
    if (e->type2 != 0) {
        RewCell(0x14d, ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6), e->layer);
    } else {
        RewCell(0x14c, ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6), e->layer);
    }
}
