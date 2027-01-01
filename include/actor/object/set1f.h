#ifndef ACTOR_OBJECT_SET1F_H
#define ACTOR_OBJECT_SET1F_H

#include "engine/functions.h"
#include "actor/object/setcommon.h"

u8 Cockpit_GetTableByte(s32 index); // 0x02025d8c, original Cockpit_GetTableByte(long) (C++ linkage, src/game/item.cpp)
void set1f_init(Entity *e);         // 0x02059fd8

#endif
