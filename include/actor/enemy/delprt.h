#ifndef ACTOR_ENEMY_DELPRT_H
#define ACTOR_ENEMY_DELPRT_H

#include "engine/functions.h"
#include "game/common_tables.h"

// Per-type flag word read by delprtInfo (flagBits, shared with other actors: index = Entity type2).

void delprtInfo(Entity *e);

#endif
