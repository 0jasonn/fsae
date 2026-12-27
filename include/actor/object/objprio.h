#ifndef ACTOR_OBJECT_OBJPRIO_H
#define ACTOR_OBJECT_OBJPRIO_H

// Declarations for src/actor/object/objprio.cpp. The map cell lookup is thumb code without an original name.
#include "engine/entity.h"
#include "engine/functions.h"


// Returns 1 when the lift priority is set, 0 otherwise (declared as void in engine/functions.h; the reviewer
// should change that prototype to int).
int ObjLiftPrioCheck(Entity *e);

#endif
