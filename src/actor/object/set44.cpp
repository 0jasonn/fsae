#include "engine/functions.h"
#include "global.h"
#include "actor/object/set44.h"
#include "game/frame_load.h"
#include "actor/object/nemoto_3.h"

// set44.cpp: 0x0206cf74 .. 0x0206d3fc, 7 functions. Address -> name:
//   0x0206cf74 Set44, 0x0206cf90 set44_init, 0x0206d060 set44_wait, 0x0206d154 set44_move, 0x0206d2e0 set44_reset,
//   0x0206d350 nemoto_writecell, 0x0206d3d0 nemoto_rewritecell

// Set44 family (module set44), 0x0206cf74 .. 0x0206d350.
// Address -> name: 0x0206cf74 Set44, 0x0206cf90 set44_init, 0x0206d060 set44_wait,
// 0x0206d154 set44_move, 0x0206d2e0 set44_reset

void Set44(Entity *e) {
    set44Table[e->action](e);
}

void set44_init(Entity *e) {
    if (e->type2 & flagBits[gameState.playerCount - 1]) {
        PutObjWork(e);
        return;
    }
    e->action = 1;
    e->speed = 0x80;
    e->spriteSettings.draw = 1;
    e->hitbox = set44Hitbox;
    nemoto_writecell(e);
    InitAnimationForceUpdate(e, 0);
    if (gameState.stageNo >= 5) {
        GetVGroup(e, set44VgroupTable[bgmIndexTable[gameState.stageNo][gameState.floorNo].frame->roomNo]);
    } else {
        GetVGroup(e, set44VgroupIds[gameState.stageNo]);
    }
}

void set44_wait(Entity *e) {
    Vars_NemotoCell *v = VARS(Vars_NemotoCell, e);
    int cellResult;
    int index;

    if (HandleTileHazard(e) != 0) {
        return;
    }
    cellResult = GetCellKind(v->cell, e->layer);
    if (cellResult == 0x4009) {
        return;
    }
    index = cellResult - 0x400a;
    if ((u16)index <= 3) {
        e->direction = (index & 3) << 3;
        e->action = 2;
        e->timer = 0x20;
        EnqueueSFX(0x15);
        nemoto_rewritecell(e);
        cellResult = GetCellKind((u16)(v->cell + cellDeltaTable[e->direction >> 3]), e->layer);
        if (cellResult == 0x148 || cellResult == 0x14a) {
            e->z.HALF.HI = -2;
        }
        return;
    }
    {
        Entity *found = GetSetWork(0xf, 4, 0);
        if (found != NULL) {
            ObjPosCopy(e, found);
        }
    }
    PutObjWork(e);
}

void set44_move(Entity *e) {
    Vars_NemotoCell *v = VARS(Vars_NemotoCell, e);
    int hitMask;

    MoveDir(e);
    hitMask = func_020862a8(e);
    if (hitMask != 0) {
        if (hitMask & 1) {
            playerWork[0].entity->contactFlags = 0xb8;
            func_02089988(&playerWork[0]);
        }
        if (hitMask & 2) {
            playerWork[1].entity->contactFlags = 0xb8;
            func_02089988(&playerWork[1]);
        }
        if (hitMask & 4) {
            playerWork[2].entity->contactFlags = 0xb8;
            func_02089988(&playerWork[2]);
        }
        if (hitMask & 8) {
            playerWork[3].entity->contactFlags = 0xb8;
            func_02089988(&playerWork[3]);
        }
    }

    e->timer--;
    if (e->timer != 0) {
        return;
    }
    if (HandleTileHazard(e) != 0) {
        return;
    }
    e->z.HALF.HI = 0;
    if (GetCollisionDataAtEntity(e) != 0) {
        Entity *found = GetSetWork(0xf, 4, 0);
        if (found != NULL) {
            ObjPosCopy(e, found);
        }
        e->spriteSettings.draw = 0;
        e->x.HALF.HI += set44MoveOffsets[e->direction >> 2];
        e->y.HALF.HI += set44MoveOffsets[(e->direction >> 2) + 1];
        nemoto_writecell(e);
        SetTileIndex(0, v->cell, e->layer);
        e->action = 3;
        e->timer = 0x3c;
    } else {
        e->action = 1;
        nemoto_writecell(e);
    }
}

void set44_reset(Entity *e) {
    Vars_NemotoCell *v = VARS(Vars_NemotoCell, e);

    e->timer--;
    if (e->timer != 0) {
        e->spriteSettings.draw ^= 1;
        return;
    }
    e->spriteSettings.draw = 1;
    e->action = 1;
    SetTileIndex(0x4009, v->cell, e->layer);
}

// nemoto family (module nemoto), 0x0206d350 .. 0x0206d3fc.
// Address -> name: 0x0206d350 nemoto_writecell, 0x0206d3d0 nemoto_rewritecell

void nemoto_writecell(Entity *e) {
    Vars_NemotoCell *v = VARS(Vars_NemotoCell, e);

    v->cell = ((e->x.HALF.HI - mapState.originX) >> 4) | (((e->y.HALF.HI - mapState.originY) >> 4) << 6);
    v->cellValue = GetTileIndex(v->cell, e->layer);
    v->cellFlag = GetCollisionData(v->cell, e->layer);
    SetTileIndex(0x4009, v->cell, e->layer);
    SetCollisionData(0xf, v->cell, e->layer);
}

void nemoto_rewritecell(Entity *e) {
    Vars_NemotoCell *v = VARS(Vars_NemotoCell, e);

    SetTileIndex(v->cellValue, v->cell, e->layer);
    SetCollisionData(v->cellFlag, v->cell, e->layer);
}
