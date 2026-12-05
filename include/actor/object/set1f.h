#ifndef ACTOR_OBJECT_SET1F_H
#define ACTOR_OBJECT_SET1F_H

#include "engine/functions.h"
#include "actor/object/setcommon.h"

// Set1f actor tables (renamed in scratch/agentF/renames.txt).
extern const EntityFunc set1f_actions[];  // set1f_actions, indexed by e->action
extern u8 set1f_typeOffset[];             // set1f_typeOffset, added to e->unk_20 by type (non-const: a const view hoists the load)
extern const s8 set1f_zTable[];           // set1f_zTable, 8 entries, z offsets cycled by timer


u8 Cockpit_GetTableByte(s32 index); // 0x02025d8c, original Cockpit_GetTableByte(long) (C++ linkage, src/game/item.cpp)
void set1f_init(Entity *e);         // 0x02059fd8

#endif
