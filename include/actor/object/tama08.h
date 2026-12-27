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

extern const EntityFunc tama08_actions[]; // Tama08 dispatcher table, indexed by GetObjNextFunction()
extern const EntityFunc tama08_normalActions[]; // tama08_normal action table, indexed by e->action
extern const u8 tama08_hitboxHorizontal[]; // hitbox of tama08 (direction bit 3 set)
extern const u8 tama08_hitboxVertical[]; // hitbox of tama08 (direction bit 3 clear)

#endif
