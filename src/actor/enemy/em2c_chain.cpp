#include "engine/functions.h"
#include "actor/enemy/em2c.h"
#include "global.h"

// Actor em2c (chain parts and their followers): set3rd, kukiRangeSet, kukiMgr, kukiDieDemoSet.

BOOL set3rd(Entity *e) {
    Entity *partA;
    Entity *partB;
    Entity *partC;
    Entity *partD;
    if ((partA = GetObjWork()) != NULL && (partB = GetObjWork2(partA)) != NULL && (partC = GetObjWork2(partB)) != NULL &&
        (partD = GetObjWork2(partC)) != NULL) {
        partA->objKind = 3;
        partB->objKind = 3;
        partC->objKind = 3;
        partD->objKind = 3;
        partA->objId = 0x2c;
        partB->objId = 0x2c;
        partC->objId = 0x2d;
        partD->objId = 0x2c;
        partA->type = 1;
        partB->type = 1;
        partD->type = 3;
        partC->type2 = 2;
        partD->type2 = 2;
        partA->parent = e;
        partB->parent = e;
        partC->parent = e;
        partD->parent = e;
        partA->child = partD;
        partB->child = partD;
        partC->child = partD;
        V(partA)->side = 0;
        V(partB)->side = 1;
        V(partA)->lockBit = 0x80;
        V(partB)->lockBit = 0x40;
        V(partA)->lockEntity = partC;
        V(partB)->lockEntity = partC;
        ObjPosCopy(e, partA);
        ObjPosCopy(e, partB);
        ObjPosCopy(e, partC);
        ObjPosCopy(e, partD);
        RegistObjWork(4, partA);
        RegistObjWork(4, partB);
        RegistObjWork(4, partC);
        RegistObjWork(5, partD);
        partC->direction = 0x20;
        VCT(e)->chainStep = 0;
        VCT(e)->chainBuilt = 1;
        return TRUE;
    }
    return FALSE;
}

// kukiRangeSet (0x0203464c): moves e towards target by `speed` (at least 4) along the angle between them, one axis at a
// time; on an axis where the remaining distance is not larger than the step, e lands exactly on the target.
// The absolute values are taken in place (step first) and the locals are declared in this order: both decide which of
// the two dying position registers the difference gets.
void kukiRangeSet(Entity *e, Entity *target, u16 speed) {
    u8 angle;
    s32 diffY;
    s32 stepY;
    s32 diffX;
    s32 stepX;
    s32 moveX;
    s32 moveY;

    angle = func_02086220(target->x.HALF.HI - e->x.HALF.HI, target->y.HALF.HI - e->y.HALF.HI);
    if (speed < 4) {
        speed = 4;
    }
    diffX = target->x.WORD - e->x.WORD;
    stepX = (speed * trigTable[angle]) << 8;
    moveX = diffX - stepX;
    if (stepX < 0) {
        stepX = -stepX;
    }
    if (diffX < 0) {
        diffX = -diffX;
    }
    if (diffX - stepX <= 0) {
        moveX = 0;
    }
    e->x.WORD += moveX;
    diffY = target->y.WORD - e->y.WORD;
    stepY = -((speed * trigTable[angle + 0x40]) << 8);
    moveY = diffY - stepY;
    if (stepY < 0) {
        stepY = -stepY;
    }
    if (diffY < 0) {
        diffY = -diffY;
    }
    if (diffY - stepY <= 0) {
        moveY = 0;
    }
    e->y.WORD += moveY;
}

void kukiMgr(Entity *e, Entity *first) {
    kukiRangeSet(first, e, VL(first->parent)->lockValue);
    Entity *second = first->child;
    kukiRangeSet(second, first, VL(second->parent)->lockValue);
    Entity *third = second->child;
    kukiRangeSet(third, second, VL(third->parent)->lockValue);
    Entity *last = third->child;
    kukiRangeSet(last, third, VL(last)->lockValue);
    ObjPosCopyOfs32(last, VC(last)->chainA, 0, 1);
}

void kukiDieDemoSet(Entity *e) {
    Entity *obj = GetEnemyWork(0x2c);
    if (obj == NULL) {
        return;
    }
    obj->type = 4;
    obj->timer = e->timer;
    ObjPosCopy(e, obj);
}
