#ifndef ACTOR_ENEMY_EM1D_H
#define ACTOR_ENEMY_EM1D_H

#include "engine/entity.h"

// Actor em1d. Functions of other units that it calls.
void seqset(Entity *e, int baseAnim);     // seqset (src/actor/enemy/seqset.cpp), signature from symbols.txt
Entity *gieniGetAimPl(void);              // gieniGetAimPl, original name
void KnockbackMoveFlying(Entity *e);

extern const u8 em1d_hitbox[];            // em1d_hitbox

#endif
