#ifndef ACTOR_OBJECT_SET30_H
#define ACTOR_OBJECT_SET30_H

#include "engine/functions.h"
#include "engine/em12_type_masks.h"
#include "game/common_tables.h"

// Counts the players and linked children that agree with the actor's animation state.
u8 motiagecheck(Entity *e);

// Actor fields of the Set30 family
typedef struct Vars_Set30 {
    /* 00 */ u8 unk_00[0x7c];
    /* 7c */ u16 typeFlag; // set by set30_init from bit 7 of type2; enables set30_move
} Vars_Set30;

#endif
