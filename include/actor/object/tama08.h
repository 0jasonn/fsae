#ifndef ACTOR_OBJECT_TAMA08_H
#define ACTOR_OBJECT_TAMA08_H

// Declarations for the Tama08 actor family.
#include "engine/functions.h"
#include "global.h"

extern "C" {
int GetObjNextFunction(void); // label, thumb: state index of the Tama08 dispatcher
}

void tama08_init(Entity *e);
void tama08_wait(Entity *e);


#endif
