#ifndef ACTOR_ENEMY_EM20_H
#define ACTOR_ENEMY_EM20_H

#include "engine/functions.h"


int magneCheck(Entity *e);     // original magneCheck(OBJ_WORK_*), nonzero when the magnet check holds
int dushInitCheck(Entity *e);  // original dushInitCheck(OBJ_WORK_*), nonzero when a dash can start

#endif
