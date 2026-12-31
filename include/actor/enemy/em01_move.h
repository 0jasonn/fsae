#ifndef ACTOR_ENEMY_EM01_MOVE_H
#define ACTOR_ENEMY_EM01_MOVE_H

#include "engine/functions.h"


// Sets a new direction sequence for em01 (original dirSeqSet(OBJ_WORK_*)), 0x0202eb54.
void dirSeqSet(Entity *e);

// em01 walking action (original em01_move(OBJ_WORK_*)), 0x0202ea2c.
void em01_move(Entity *e);

#endif
