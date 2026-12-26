#include "engine/functions.h"
#include "engine/player.h"
#include "global.h"
#include "engine/em12_type_masks.h"
#include "actor/object/set2e.h"
#include "actor/object/warpcenter.h"

// warpcenter, 0x0205dd0c: spawns the four (or playerCount) set-4 children around the centre, a set-0x37 marker when
// the game is not active, and moves the camera target. The ROM tests periodicFlag twice (the redundant == 0 return is kept).
void warpcenter(Entity *e) {
    u8 index;
    s32 lim;
    u8 limit;
    const s16 *offsets;
    Entity *child;

    e->action = 1;
    if (gameState.periodicFlag != 0) {
        if (gameState.periodicFlag == 0) {
            return;
        }
        if ((em12_typeMasks[0] & 1) == 0) {
            return;
        }
    }
    if (taskId == 2) {
        lim = gameState.playerCount - 1;
    } else {
        lim = 3;
    }
    limit = lim;
    offsets = rr_type0_posTable[limit];
    for (index = 0; index <= limit; index++) {
        child = GetSetWork(4, 1, e->type2);
        if (child != NULL) {
            child->x.HALF.HI = e->x.HALF.HI + offsets[index * 2];
            child->y.HALF.HI = e->y.HALF.HI + offsets[index * 2 + 1];
            ResolveCollisionLayer(child);
        }
    }
    if (gameState.active == 0 && gameState.periodicFlag == 0) {
        child = GetSetWork(0x37, 0, 0);
        if (child != NULL) {
            ObjPosCopy(e, child);
        }
    }
    gameState.targetX = e->x.HALF.HI;
    gameState.targetY = e->y.HALF.HI;
    PutObjWork(e);
}
