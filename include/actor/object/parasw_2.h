#ifndef ACTOR_OBJECT_PARASW_2_H
#define ACTOR_OBJECT_PARASW_2_H

#include "actor/object/setcommon.h"

// Helpers defined in src/actor/object/set1a.cpp (original names check_flag / check_next).
int check_flag(unsigned long mask, unsigned char start, unsigned char count);
int check_next(unsigned long mask, unsigned char start, unsigned char count);

// Action dispatch tables of the parasw actors (parasw01_actions, parasw02_actions). (Provisional names.)
extern const EntityFunc parasw01_actions[];
extern const EntityFunc parasw02_actions[];
extern const EntityFunc parasw_typeActions[]; // indexed by e->type

#endif
