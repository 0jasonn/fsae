#ifndef ACTOR_OBJECT_PUTOBJ_H
#define ACTOR_OBJECT_PUTOBJ_H

#include "engine/functions.h"
#include "actor/enemy/enemycommon.h"
#include "actor/object/set_init.h"
#include "engine/objwork.h"

#include "engine/obj_list.h"   // EntityNode: the links of the object lists (next is NULL when the pool slot is free)
#include "game/common_tables.h"

// Fields of a parent object that PutObjWork updates when a child goes away.
typedef struct PutObjOwner {
    u8 pad_00[0x62];
    u16 childCount;  // 0x62
    u16 childFlags;  // 0x64
} PutObjOwner;

extern const u16 tamaInitTable[];
extern const u16 *const tamaInitSubTables[];

#endif
