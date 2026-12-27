#ifndef ACTOR_ENEMY_EM0E_UNITS_H
#define ACTOR_ENEMY_EM0E_UNITS_H

// Functions of other units that the em0e actor calls.
#include "engine/functions.h"

void hippariCheck(Entity *e); // original hippariCheck(OBJ_WORK_*), 0x0202d5bc
void darumaMgr(Entity *e); // original darumaMgr(OBJ_WORK_*), 0x0202e708, defined in em0f.cpp
extern "C" int func_02085294(Entity *e); // GBA code, no original name; returns a state index

#endif
