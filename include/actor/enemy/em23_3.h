#ifndef ACTOR_ENEMY_EM23_3_H
#define ACTOR_ENEMY_EM23_3_H

#include "engine/functions.h"


// Actor-specific fields of em23 (Offsets are those of Entity).
typedef struct Vars_em23 {
    u8 unk_00[0x6c];
    u16 respawnDelay; // 0x6c: set to 600 by em23_init when it is nonzero
} Vars_em23;

#endif
