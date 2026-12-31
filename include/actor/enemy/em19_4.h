#ifndef ACTOR_ENEMY_EM19_4_H
#define ACTOR_ENEMY_EM19_4_H

#include "engine/functions.h"
#include "actor/enemy/effectset.h"
#include "actor/enemy/waitset.h"


void bgobj_moveset(Entity *e, u8 moveId); // original moveset(OBJ_WORK_*, unsigned char)
void setActionAnim3(Entity *e);          // original setActionAnim3(OBJ_WORK_*)

// Actor-specific fields of em19 (Entity offsets 0x70 onwards).
typedef struct Vars_em19 {
    u8 unk_00[0x70];
    u16 waitTimer;   // 0x70: frames to wait before the next check
    u8 lastHealth;   // 0x72: health seen at the last update (a change means a hit)
    u8 moveTimer;    // 0x73: frames until the next hop decision
} Vars_em19;

#endif
