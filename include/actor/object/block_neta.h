#ifndef ACTOR_OBJECT_BLOCK_NETA_H
#define ACTOR_OBJECT_BLOCK_NETA_H

#include "engine/functions.h"
#include "actor/object/setcommon.h"

// Block (neta) actor tables. (Provisional names.)
extern const EntityFunc block_neta_typeActions[]; // block_neta_typeActions, indexed by e->type
extern u16 block_neta_pairs[];                    // (x, y) pairs (non-const: the loads repeat after each store)

void block_neta_typeDispatch(Entity *e); // 0x02059d74
void block_neta00(Entity *e);            // 0x02059d90

#endif
