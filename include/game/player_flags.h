#ifndef GAME_PLAYER_FLAGS_H
#define GAME_PLAYER_FLAGS_H

#include "types.h"

#include "engine/player.h"

// 8-byte per-player flags entry (enemyTypeFlags, indexed by player). The entity type table is shared with
// CheckKenBeam/2 in state_02049020.c.
typedef struct PlayerFlags {
    /* 00 */ u32 flags;
    /* 04 */ u8 unk_04;
    /* 05 */ u8 fieldBits;
    /* 06 */ union {
        u16 counter;
        u16 unk_06; // stage-select name for the same field
    };
} PlayerFlags;
extern PlayerFlags enemyTypeFlags[];


#endif
