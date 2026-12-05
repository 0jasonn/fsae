#ifndef ACTOR_OBJECT_SET2E_H
#define ACTOR_OBJECT_SET2E_H

#include "engine/functions.h"

extern const EntityFunc set2e_actions[]; // set2e_actions, indexed by e->action
extern const s8 data_020d8a34[];         // vertical bob offset table, indexed by subtimer & 7
extern u8 data_0212c4e4;                 // current task (see game/task.cpp)

void set2e_move(Entity *e); // 0x0205aae8, original set2e_move(OBJ_WORK_*)

#endif
