#ifndef ACTOR_OBJECT_OBJDISPATCH_H
#define ACTOR_OBJECT_OBJDISPATCH_H

#include "engine/functions.h"

extern "C" {
void objDispatchAction(Entity *e);
void objDispatchPutWork(Entity *e);
}

#endif
