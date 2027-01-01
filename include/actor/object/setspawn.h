#ifndef ACTOR_OBJECT_SETSPAWN_H
#define ACTOR_OBJECT_SETSPAWN_H

#include "engine/entity.h"
#include "engine/objwork.h"

// Original name of AssignObj(void *): C++ linkage (_Z9AssignObjPv). Returns 1 when the pointer lies in the object pool.
int AssignObj(void *obj);

extern "C" {
void Set_TrySpawnChild(Entity *parent, u8 tableIndex, Entity *target); // 0x0207c408
}

#endif
