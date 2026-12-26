#ifndef ACTOR_OBJECT_SET14_2_H
#define ACTOR_OBJECT_SET14_2_H

#include "engine/functions.h"

// Set14 rotation helpers (src/actor/object/set14_2.cpp)
u8 plkaiten(Entity *e, Entity *other);            // 0x02064a20, original plkaiten(OBJ_WORK_*, OBJ_WORK_*) (C++ linkage)
extern const u32 flagBits[];                      // flag per entity type (flagBits, 0x020cf9b8)
extern const s8 set14_kaitenOffsets[];                  // (dx, dy) pairs of the rotation path, indexed by turn state (set14_kaitenOffsets)

#endif
