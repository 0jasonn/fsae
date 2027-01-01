#include "engine/functions.h"
#include "engine/player.h"
#include "actor/object/setspawn.h"
#include "game/droptable.h"

// Rolls a child from the spawn tables of the parent. 0x0207c408.
void Set_TrySpawnChild(Entity *parent, u8 tableIndex, Entity *target) {
    u8 kind;
    u8 typeIndex;
    u8 roll;
    const u8 *record;
    Entity *child;

    if (objWorkCount > 0x70) {
        return;
    }
    if (GetCollisionDataAtEntity(parent) != 0) {
        return;
    }
    if (target == NULL) {
        return;
    }
    if ((Random() & 0xff) >= Set_SpawnChanceTable[tableIndex]) {
        return;
    }
    if (AssignObj(target) != 0 && target->objKind != 3 && target->type <= 3) {
        typeIndex = gameState.itemLevel[target->type];
    } else {
        typeIndex = 5;
    }
    roll = Random() & 0x1f;
    kind = Set_KindTables[tableIndex][gameState.stageNo][typeIndex][roll];
    record = Set_KindRecords[kind];

    switch (kind) {
    case 0x0e:
        child = GetObjWork();
        if (child == NULL) {
            return;
        }
        child->objKind = 8;
        child->objId = 4;
        child->type = 0xff;
        ObjPosCopy(parent, child);
        child->x.HALF.HI = parent->x.HALF.HI;
        child->y.HALF.HI = parent->y.HALF.HI;
        child->drawFlags.sortPriority = 0;
        RegistObjWork(2, child);
        return;
    case 0x11:
        if (Set_Kind11Threshold[gameState.stageNo] >= (Random() & 0x1f)) {
            record = Set_KindRecords[13];
        } else {
            record = Set_KindRecords[6];
        }
        break;
    case 0x12:
        if (Set_Kind12Threshold[gameState.heartLevel] >= (Random() & 0x1f)) {
            record = Set_KindRecords[8];
        } else {
            record = Set_KindRecords[7];
        }
        break;
    }

    child = GetSetWork(record[0], record[1], record[2]);
    if (child == NULL) {
        return;
    }
    child->x.HALF.HI = parent->x.HALF.HI;
    child->y.HALF.HI = parent->y.HALF.HI;
    child->layer = parent->layer & ~0x3000;
    UpdateSpriteForCollisionLayer(child);
}
