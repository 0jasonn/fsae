#ifndef ACTOR_ENEMY_EM17_H
#define ACTOR_ENEMY_EM17_H

#include "engine/functions.h"

// Actor fields of em17 (file-local overlay, offsets from the original code).
typedef struct Vars_em17 {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ Entity *target; // player it runs away from (set in em17_move)
    /* 68 */ u8 unk_68[0x8];
    /* 70 */ union {
        u8 liftFlag;    // set by em17_batabata, cleared by em17_lift_throw
        u16 shakeTimer; // countdown in buruburu, also set by em17_fall
    } field70;
    /* 71 */ u8 unk_71;
    /* 72 */ u8 fleeFlag; // non-zero while the actor runs away
    /* 73 */ u8 fleeTimer; // frames it keeps running after the last player seen
} Vars_em17;

#define V(e) VARS(Vars_em17, e)


int buruburu(Entity *e); // returns 1 while the actor is still shaking

#endif
