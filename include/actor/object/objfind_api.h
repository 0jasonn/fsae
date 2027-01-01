#ifndef ACTOR_OBJECT_OBJFIND_API_H
#define ACTOR_OBJECT_OBJFIND_API_H

// Functions defined in src/object/objfind*.cpp.

#include "engine/entity.h"

extern "C" {
Entity *findObj(u8 kind, u8 id);
u32 getNumberOfObj(u8 kind, u8 id);
}

#endif
