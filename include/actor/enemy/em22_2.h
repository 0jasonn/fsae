#ifndef ACTOR_ENEMY_EM22_2_H
#define ACTOR_ENEMY_EM22_2_H

#include "engine/functions.h"
#include "actor/enemy/em22.h"

#include "engine/frame_counter.h"


// Actor-specific fields of em22 (0x64 onwards, see Entity for the rest).
typedef struct Vars_em22 {
    u8 unk_00[0x64];
    Entity *aimTarget;  // 0x64: player the actor aims at, from FindTargetInRange
    u8 unk_68[0x14];
    u8 damageStage;     // 0x7c: number of hits taken (0..3), moves to the next pose
    u8 damageTimer;     // 0x7d: frames left in the current damage stage
    u8 speedTimer;      // 0x7e: frames until the speed is raised again (spdmgr)
} Vars_em22;

void spdmgr(Entity *e); // original spdmgr(OBJ_WORK_*), speed up while the actor moves

#endif
