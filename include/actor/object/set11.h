#ifndef ACTOR_OBJECT_SET11_H
#define ACTOR_OBJECT_SET11_H

#include "engine/functions.h"

extern u16 scrollArgs[3];                // affine source (scale x, scale y, rotation) for ObjAffineSet2

void Set11(Entity *e);        // 0x020635bc
void set11_init(Entity *e);   // 0x020635d8

#endif
