#ifndef ACTOR_OBJECT_SET1A_H
#define ACTOR_OBJECT_SET1A_H

#include "engine/entity.h"

// Set1a / parasw actor tables (file-local declarations, not shared).
extern const EntityFunc set1a_actions[];     // set1a_actions, indexed by e->action
extern const EntityFunc set1b_typeActions[]; // switch sequences, indexed by e->type (see Set1b)
extern const EntityFunc parasw00_actions[];  // parasw00_actions, indexed by e->action

#endif
