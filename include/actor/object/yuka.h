#ifndef ACTOR_OBJECT_YUKA_H
#define ACTOR_OBJECT_YUKA_H

#include "types.h"

// The moving floor (src/actor/object/yuka.cpp, gba/gba_cell.s).
typedef struct Vars_Yuka {
    /* 00 */ u8 unk_00[0x60];
    /* 60 */ u32 yukaFlags; // bits 0-3: player n stands on it (CheckPlayersOnFloor), bits 4-7: a player is on this side of the middle
} Vars_Yuka;

// yukaSetPlayerSide: where the player is, seen from the middle of the floor
#define YUKA_PLAYER_ABOVE 0x10
#define YUKA_PLAYER_RIGHT 0x20
#define YUKA_PLAYER_BELOW 0x40
#define YUKA_PLAYER_LEFT 0x80

#endif
