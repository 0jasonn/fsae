#ifndef ACTOR_OBJECT_ARROW_H
#define ACTOR_OBJECT_ARROW_H

// Arrow actor (src/actor/object/arrow*.cpp).
#include "engine/functions.h"

void UpdateProjectileLayer(Entity *e);

#include "engine/player.h"

// Arrow-only fields that Entity does not name (overlay on unk_64).
typedef struct ArrowVars {
    u8 unk_00[0x64];
    s32 hitOffsetX; // 0x64: low half is the x offset of the wall-hit probe
    s32 hitOffsetY; // 0x68: low half is the y offset of the wall-hit probe
    u8 lifetime;    // 0x6c: frames left; the arrow blinks for the last 0x18
} ArrowVars;

void arrow_init(Entity *e); // arrow_init(OBJ_WORK_ *), 0x02021004

#endif
