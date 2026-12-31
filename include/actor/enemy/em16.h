#ifndef ACTOR_ENEMY_EM16_H
#define ACTOR_ENEMY_EM16_H

#include "engine/functions.h"

// Actor fields of em16 (file-local overlay, offsets from the original code).
typedef struct Vars_em16 {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ Entity *target; // entity the actor steers towards (set by em16_kyoro / kyoroSet clears it)
    /* 68 */ u8 unk_68[0x8];
    /* 70 */ u16 waitTimer; // frame counter, counted down in frontCheck; em16_nage sets it to 0x3c
} Vars_em16;

#define V(e) VARS(Vars_em16, e)


void kyoroSet(Entity *e);
BOOL frontCheck(Entity *e);
void UpdateAnimationFourFrames(Entity *e); // four more animation steps

#endif
