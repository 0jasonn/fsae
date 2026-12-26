#ifndef ACTOR_ENEMY_DUSH_CHECK_H
#define ACTOR_ENEMY_DUSH_CHECK_H

#include "engine/functions.h"
#include "actor/enemy/attset.h"

#include "engine/map_state.h"
#include "actor/object/frontcheck.h" // cellDeltaTable

// 1 when the cell at the end of the dash is open for it (original dushCheck(OBJ_WORK_*)), 0x0203ee28.
int dushCheck(Entity *e);

#endif
