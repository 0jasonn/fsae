#ifndef ACTOR_OBJECT_SET30_H
#define ACTOR_OBJECT_SET30_H

#include "engine/functions.h"

// Unnamed helpers used by motiagecheck: func_02084110 returns the player mask, CountBits (functions.h) counts its bits.

// The definition returns int; its callers use the u8 form in actor/object/set30_2.h (both are needed to match)
int motiagecheck(Entity *e);

extern const u32 flagBits[];
extern const s8 motiaAnimTable[];
#include "engine/em12_type_masks.h"

#endif
