#ifndef ACTOR_ENEMY_EM2F_H
#define ACTOR_ENEMY_EM2F_H

#include "engine/player.h"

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
extern const EntityFunc em2f_actions[];
extern const u8 em2f_hitbox[];
extern const u8 em2f_healthByDifficulty[];
extern const u8 em2f_mapData[];
#include "engine/pltt_upload_mask.h"
#include "engine/cockpit_state.h"
extern const u16 em2f_tsubomiSpeeds[];
extern const u32 flagBits[];
extern const s16 trigTable[];
extern const u8 em2f_fiveAttackCounts[];
#include "engine/frame_counter.h"
extern const u8 em2f_slotNext[][8];
extern const u16 *const em2f_tsubomiPaths[];
extern const u8 em2f_moveGateMasks[];
extern const u8 em2f_stormPlayerBits[];
extern const u16 *const em2f_stormPaths[];
extern const u16 *const em2f_fivePaths[];
extern const u8 em2f_vitalThresholds[][2];

void em2f_stormSmash(Entity *e); // 0x020379d8
void stormMove(Entity *e);       // 0x02038414


#endif
