#ifndef ACTOR_OBJECT_SET34_H
#define ACTOR_OBJECT_SET34_H

#include "engine/functions.h"

// Actor fields of the Set34 family (file-local overlay).
typedef struct Vars_Set34 {
    /* 00 */ u8 unk_00[0x78];
    /* 78 */ u16 cellIndex; // map cell of the actor (word 0x78)
    /* 7a */ u8 unk_7a;
    /* 7b */ u8 cellMode;   // BG_BUFF_.attr byte of the cell, passed to SetCollisionData by set34_move
} Vars_Set34;

extern const u8 *const set34_hitboxes[]; // hitboxes, indexed by type

void set34_init(Entity *e);

#endif
