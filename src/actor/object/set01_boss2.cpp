#include "engine/functions.h"
#include "actor/object/set01.h"
#include "actor/object/setcommon.h"
#include "global.h"

// Drops two rings of 8 items, then creates the objects that follow the boss at the place of the stage, four more items,
// sets bit 0 of the flags of area 0 and removes itself.
void set01_boss2(Entity *e) {
    Entity *child;
    const u8 *row;
    u8 i;
    u8 index;

    if (e->timer != 0) {
        e->timer--;
        row = set01_bossDropTypes + ((VSET01(e)->stageLevel << 4) + ((e->timer & 1) << 3));
        index = Random() & 7;
        for (i = 0; i < 8; i++) {
            child = GetSetWork(0, row[index], 1);
            if (child != NULL) {
                child->direction = (((i * 2) + (e->timer << 4)) & 0x1f) | 0x80;
                child->speed = 0x60;
                child->zVelocity = set01_bossDropZVelocities[Random() & 3] << 12;
                ObjPosCopy(e, child);
            }
            index = (index + 1) & 7;
        }
        return;
    }
    if (e->type == 0x2c) {
        child = GetSetWork(0x67, 1, 0);
        if (child != NULL) {
            ObjPosCopy(e, child);
        }
    }
    if (e->type != 0xf) {
        child = GetSetWork(4, 0, 0);
    } else {
        child = GetSetWork(0x66, 0, 0);
    }
    if (child != NULL) {
        child->x.HALF.HI = set01_bossChildPositions[gameState.stageNo * 2];
        child->y.HALF.HI = set01_bossChildPositions[gameState.stageNo * 2 + 1];
        child->layer = 0x4000;
    }
    for (i = 0; i < 4; i++) {
        child = GetSetWork(0, 7, 1);
        if (child != NULL) {
            child->x.HALF.HI = set01_bossChildPositions[gameState.stageNo * 2];
            child->y.HALF.HI = set01_bossChildPositions[gameState.stageNo * 2 + 1];
            child->layer = 0x4000;
        }
    }
    em12_typeMasks[0] |= 1;
    PutObjWork(e);
}
