#include "engine/functions.h"
#include "global.h"
#include "actor/object/setcommon.h"
#include "actor/object/set09.h"
#include "game/common_tables.h"

// Enemy spawning of the set09 spawner.

typedef struct Vars_Setenemy_Child {
    /* 00 */ u8 unk_00[0x68];
    /* 68 */ u8 slot; // parent slot + 1
    /* 69 */ u8 unk_69[7];
    /* 70 */ u8 objIdCopy;
    /* 71 */ u8 typeCopy;
    /* 72 */ u8 type2Copy;
} Vars_Setenemy_Child;

// Makes an enemy from a free slot of the spawner's list. The object starts as set actor 0x0a, which brings the enemy
// out after `index` frames.
void set6b_setenemy(Entity *e, u8 index) {
    Entity *obj;
    s32 slot;

    slot = FindFirstClearBit(VARS(Vars_Set09, e)->usedSlotBits);
    obj = GetObjWork();
    if (obj == NULL) {
        return;
    }
    if (InitObjFromEntry(obj, VARS(Vars_Set09, e)->info + slot * 4, e->areaIndex) == 0) {
        return;
    }
    VARS(Vars_Setenemy_Child, obj)->objIdCopy = obj->objId;
    VARS(Vars_Setenemy_Child, obj)->typeCopy = obj->type;
    VARS(Vars_Setenemy_Child, obj)->type2Copy = obj->type2;
    obj->linkedEntity = e;
    VARS(Vars_Setenemy_Child, obj)->slot = slot + 1;
    obj->areaIndex = e->areaIndex;
    obj->objKind = 6;
    obj->objId = 0x0a;
    obj->subtimer = index;
    VARS(Vars_Set09, e)->spawnCount = VARS(Vars_Set09, e)->spawnCount + 1;
    VARS(Vars_Set09, e)->usedSlotBits = VARS(Vars_Set09, e)->usedSlotBits | (u16)flagBits[slot];
}
