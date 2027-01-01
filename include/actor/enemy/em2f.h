#ifndef ACTOR_ENEMY_EM2F_H
#define ACTOR_ENEMY_EM2F_H

#include "engine/player.h"
#include "engine/map_lists.h"   // MapLoadEntry

typedef struct Vars_02036ca4 {
    /* 00 */ u8 unk_00[0x6e];
    /* 6e */ u16 attackCounter;
    /* 70 */ u8 subPhase;
    /* 71 */ u8 tsubomiSlot;
    /* 72 */ u8 stormRadius; // distance of the ring bullets (tama10) from the actor
    /* 73 */ u8 stormPhase;  // added to the direction of every ring bullet
    /* 74 */ const u16 *pathCursor; // path
    /* 78 */ u16 targetX; // target x
    /* 7a */ u16 targetY; // target y
    /* 7c */ u8 attackSeed; // attack history
    /* 7d */ u8 stormDir;  // +1 or 0xff (-1): swing direction added to stormPhase
    /* 7e */ u8 pathWait;
} Vars_02036ca4;
#define V(e) VARS(Vars_02036ca4, e)

#include "engine/blend_request.h"
#include "engine/map_state.h"
extern const MapLoadEntry em2f_mapData[];
#include "engine/pltt_upload_mask.h"
#include "engine/cockpit_state.h"
#include "engine/frame_counter.h"
#include "engine/sine_table.h"
#include "game/common_tables.h"

void em2f_stormSmash(Entity *e); // 0x020379d8
void stormMove(Entity *e);       // 0x02038414

#endif
