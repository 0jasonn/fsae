#ifndef ACTOR_ENEMY_EM18_2_H
#define ACTOR_ENEMY_EM18_2_H

#include "engine/functions.h"

// em18 dispatch tables in ROM (index = e->action).
extern const EntityFunc em18_actionTable[]; // em18_actionTable
extern const EntityFunc em18_type0Table[];  // em18_type0Table

#include "actor/enemy/delprt.h"
extern "C" void func_02084a20(Entity *e);   // GBA code, no original name

#endif
