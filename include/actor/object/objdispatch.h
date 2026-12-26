#ifndef ACTOR_OBJECT_OBJDISPATCH_H
#define ACTOR_OBJECT_OBJDISPATCH_H

#include "engine/functions.h"

// State table indexed by e->objId (objDispatchTable), used by objDispatchClearContact
extern const EntityFunc objDispatchTable[];
extern "C" {
void objDispatchAction(Entity *e);
void objDispatchPutWork(Entity *e);
}

#endif
