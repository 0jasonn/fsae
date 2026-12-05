#ifndef ACTOR_OBJECT_SET11_H
#define ACTOR_OBJECT_SET11_H

#include "engine/functions.h"

extern const EntityFunc data_020d9f70[]; // set11 state table, indexed by e->action
extern const u8 data_020d9f66[];         // hitbox
extern u16 scrollArgs[3];                // affine source (scale x, scale y, rotation) for ObjAffineSet2

void Set11(Entity *e);        // 0x020635bc
void set11_init(Entity *e);   // 0x020635d8

#endif
