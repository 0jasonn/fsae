#ifndef ACTOR_OBJECT_SET41_H
#define ACTOR_OBJECT_SET41_H

#include "engine/functions.h"
#include "engine/player.h"

// Actor fields of the Set41 family (file-local overlay).
typedef struct Vars_Set41 {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 typeBits;  // ParseTypeBits(type2)
    /* 64 */ u16 counter;   // starts at the timer, +0x1f4 when the timer is in the list below
} Vars_Set41;

extern "C" void RegisterInteractEntity(Entity *e);
#include "engine/em12_type_masks.h"

#endif
