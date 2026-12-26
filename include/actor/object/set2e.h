#ifndef ACTOR_OBJECT_SET2E_H
#define ACTOR_OBJECT_SET2E_H

#include "engine/functions.h"
#include "engine/task_state.h"

extern const EntityFunc set2e_actions[]; // set2e_actions, indexed by e->action
extern const s8 set2e_floatOffsets[];         // vertical bob offset table, indexed by subtimer & 7

void set2e_move(Entity *e); // 0x0205aae8, original set2e_move(OBJ_WORK_*)

#endif
