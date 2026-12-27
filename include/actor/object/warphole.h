#ifndef ACTOR_OBJECT_WARPHOLE_H
#define ACTOR_OBJECT_WARPHOLE_H

// Functions of other units that the warp hole calls.
#include "engine/functions.h"

void pos_copy(Entity *src, Entity *dst); // 0x0205e05c, original name pos_copy(OBJ_WORK_*, OBJ_WORK_*)
// 0x0205e114, original warphole_exit(OBJ_WORK_*), defined in src/actor/object/warphole.cpp
void warphole_exit(Entity *e);

#endif
