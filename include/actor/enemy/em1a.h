#ifndef ACTOR_ENEMY_EM1A_H
#define ACTOR_ENEMY_EM1A_H

#include "engine/entity.h"

// Actor em1a (original names from the debug build). See src/actor/enemy/em1a.cpp.
typedef struct Vars_Em1a {
    /* 00 */ u8 unk_00[0x64];
    /* 64 */ u8 unk_64[0xa];
    /* 6e */ u16 revivalTimer;   // set to 0x2d0 on a spawned copy, counts down while the enemy is revived
    /* 70 */ const u8 *infoPtr;  // current entry of the route table, see em1a_getNextInfo
    /* 74 */ const u8 *infoBase; // start of the route table returned by GetInfoAdrs
    /* 78 */ u16 targetX;        // next waypoint x, used by the em1a_move_* functions
    /* 7a */ u16 targetY;        // next waypoint y
    /* 7c */ u16 homeX;          // position at init, copied to a spawned copy by em1a_damage
    /* 7e */ u16 homeY;
} Vars_Em1a;

// ROM tables and data (names from symbols.txt)
#include "engine/frame_counter.h"

#include "engine/data_0212c540.h"

void em1a_getNextInfo(Entity *e);

#endif
