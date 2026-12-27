#ifndef ACTOR_ENEMY_EM19_6_H
#define ACTOR_ENEMY_EM19_6_H

// Functions of the em19 actor and bgobj_poscopy.
#include "engine/functions.h"

void bgobj_poscopy(Entity *e);                        // _Z13bgobj_poscopyP9OBJ_WORK_
extern const EntityFunc em19_mainTable[];             // em19_mainTable, dispatch by e->action for the child Em19 type

#endif
