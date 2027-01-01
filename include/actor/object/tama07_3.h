#ifndef ACTOR_OBJECT_TAMA07_3_H
#define ACTOR_OBJECT_TAMA07_3_H

// Declarations for the tama07 unit src/actor/object/tama07.cpp.
#include "engine/functions.h"
#include "global.h"

extern "C" {
int tamaMove2(Entity *e);   // thumb label: nonzero while the actor should keep moving
}

void tama07_remove(Entity *e);  // _Z13tama07_removeP9OBJ_WORK_, src/actor/object/tama07.cpp

#endif
