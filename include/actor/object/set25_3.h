#ifndef ACTOR_OBJECT_SET25_3_H
#define ACTOR_OBJECT_SET25_3_H

#include "engine/functions.h"

// Callees and tables of the kudake and smoke functions that engine/functions.h and object/set25.h do not declare.
extern "C" void kudakeSet(Entity *e);     // original kudakeSet(OBJ_WORK_*), 0x0206677c
void recell0(Entity *e);                    // original name recell0, 0x02066910 (not yet decompiled)
extern const s8 set25_kudakeXOffsets[];            // per-type offset of the kudake spawn position (set25_kudakeXOffsets)
extern const u8 set25_damageByHurtType[];            // damage per contact byte, indexed by the other entity's hurtType (set25_damageByHurtType)
extern const u8 set25_smokeXOffsets[];            // x/y offset of the smoke pieces, indexed by timer >> 1 (set25_smokeXOffsets)

#endif
