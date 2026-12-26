#ifndef ACTOR_ENEMY_EFFECTSET_H
#define ACTOR_ENEMY_EFFECTSET_H

#include "engine/functions.h"

// Per-type byte table in ROM (effectset_effectTypes), indexed by e->type, passed to GetSetWork.
extern const u8 effectset_effectTypes[];

// Spawns the effect actor of this entity's type at its position.
void effectset(Entity *e);

#endif
