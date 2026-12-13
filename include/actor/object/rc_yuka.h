#ifndef ACTOR_OBJECT_RC_YUKA_H
#define ACTOR_OBJECT_RC_YUKA_H

#include "engine/entity.h"

void rc_move(Entity *e); // original rc_move(OBJ_WORK_*), C++ linkage

extern "C" {
void rc_yukaMove(Entity *e);   // original yukaMove(OBJ_WORK_*)
}

#endif
