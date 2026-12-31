#ifndef ACTOR_ENEMY_EM00_H
#define ACTOR_ENEMY_EM00_H

// Tables of the em00 actor: per-action handler table and the function table passed to the handlers.
#include "engine/functions.h"
#include "game/cockpitdata.h"

#include "engine/em12_type_masks.h"

BOOL trapAttBitCheck(Entity *e); // original trapAttBitCheck(OBJ_WORK_*), defined later in the E units

#include "engine/data_0212c540.h"

void getmoveinfo(Entity *e);

#endif
