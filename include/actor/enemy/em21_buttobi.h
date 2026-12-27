#ifndef ACTOR_ENEMY_EM21_BUTTOBI_H
#define ACTOR_ENEMY_EM21_BUTTOBI_H

#include "engine/functions.h"

extern "C" {
void ProcessMovement4(Entity *e); // one move step, only cell 0x20 is free
}

// Knock-back step of em21 (original em21_buttobi(OBJ_WORK_*)), 0x0203f228.
void em21_buttobi(Entity *e);

#endif
