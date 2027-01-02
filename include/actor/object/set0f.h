#ifndef ACTOR_OBJECT_SET0F_H
#define ACTOR_OBJECT_SET0F_H

#include "engine/entity.h"

// Fields of the effect set0f (gba/gba_misc.s), as far as they are known
typedef struct Vars_Set0f {
    /* 00 */ u8 entity[0x58];
    /* 58 */ Entity *spawner; // gets its child back when the effect is over
    /* 5c */ u8 unk_5c[4];
    /* 60 */ u8 spawnSlot; // 1 + bit in the childFlags of the spawner; 0: none
} Vars_Set0f;

#endif
