#ifndef ACTOR_OBJECT_HEART_LIFT_H
#define ACTOR_OBJECT_HEART_LIFT_H

#include "engine/functions.h"
#include "engine/player.h"

// Actor fields of the heart lift (file-local overlay).
typedef struct Vars_HeartLift {
    /* 00 */ u8 unk_00[0x72];
    /* 72 */ u16 holdTimer; // counts down while the lift waits in heart_lift_end
    /* 74 */ u8 unk_74;
    /* 75 */ u8 phase;      // 0 = placing, 1 = placed, 2 = lever moving
} Vars_HeartLift;

extern const s8 heartLiftOffsetTable[]; // heartLiftOffsetTable, dx/dy pairs indexed by animationState
void nemoto_leverMove(Entity *e);

#endif
