#include "engine/functions.h"
#include "global.h"
#include "actor/object/set2f.h"
#include "actor/object/object_handlers.h"
#include "engine/em12_type_masks.h"

// Actor set2f: a lever that flips the area mask bit of its type when something touches it.

extern const u32 flagBits[]; // flagBits, indexed by e->type

void rewlever(Entity *e);
void set2f_move(Entity *e);

static const EntityFunc set2f_actions[] = {set2f_init, set2f_move}; // indexed by e->action
static const u8 set2f_hitbox[] = {0, 0, 0, 0, 0, 0, 4, 4}; // hitbox of the lever

// Allows a new flip once the iframes are over, then runs the handler of the current action.
void Set2f(Entity *e) {
    if (e->iframes == 0) {
        VARS(Vars_Set2f, e)->triggered = 0;
    }
    set2f_actions[e->action](e);
}

// Sets the hitbox, takes the lever position from the area mask bit (or sets the bit when type2 says it starts on) and
// draws it.
void set2f_init(Entity *e) {
    e->action++;
    e->statusFlags = 0x89;
    e->hitType = 0x39;
    e->collisionMask = 0x20aa;
    e->hurtType = 0x3f;
    e->hitbox = set2f_hitbox;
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

// On a new contact flips the lever and its area mask bit, redraws it and plays a sound.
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

// Writes the map cell of the lever as on (0x14d) or off (0x14c), by type2.
void rewlever(Entity *e) {
    if (e->type2 != 0) {
        RewCell(0x14d, ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6), e->layer);
    } else {
        RewCell(0x14c, ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6), e->layer);
    }
}
