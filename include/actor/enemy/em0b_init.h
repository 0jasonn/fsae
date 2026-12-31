#ifndef ACTOR_ENEMY_EM0B_INIT_H
#define ACTOR_ENEMY_EM0B_INIT_H

#include "engine/functions.h"

// Overlay of the fields em0b_init touches (offsets are those of Entity).
typedef struct Vars_Em0bInit {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ u32 counter78; // cleared on init; em0b_move counts it up to 0x3c (unsigned compare)
    /* 7c */ u16 slideLimit; // em0b_move: x or y coordinate where the slide turns around
} Vars_Em0bInit;

extern const u8 em0b_hitbox[]; // hitbox of em0b, also used by em2b

// Starts em0b (original em0b_init(OBJ_WORK_*)), 0x0202c260.
void em0b_init(Entity *e);

#endif
