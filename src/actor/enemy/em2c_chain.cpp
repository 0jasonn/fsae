#include "engine/functions.h"
#include "actor/enemy/em2c.h"
#include "global.h"

// Actor em2c: creating the objects of the second and third stage and moving the stems.

// set2nd (0x0203432c): makes the six objects of the second stage (two levers, two locks and two end parts), places
// them around the controller and registers them. Returns 0 when there are not enough free work objects.
int set2nd(Entity *e) {
    Entity *partA;
    Entity *partB;
    Entity *partC;
    Entity *partD;
    Entity *partE;
    Entity *partF;
    if ((partA = GetObjWork()) != NULL && (partB = GetObjWork2(partA)) != NULL && (partC = GetObjWork2(partB)) != NULL &&
        (partD = GetObjWork2(partC)) != NULL && (partE = GetObjWork2(partD)) != NULL &&
        (partF = GetObjWork2(partE)) != NULL) {
        partA->objKind = 3;
        partB->objKind = 3;
        partC->objKind = 3;
        partD->objKind = 3;
        partE->objKind = 3;
        partF->objKind = 3;
        partA->objId = 0x2c;
        partB->objId = 0x2c;
        partC->objId = 0x2d;
        partD->objId = 0x2d;
        partE->objId = 0x2c;
        partF->objId = 0x2c;
        partA->type = 1;
        partB->type = 1;
        partE->type = 3;
        partF->type = 3;
        partC->type2 = 1;
        partD->type2 = 1;
        partE->type2 = 1;
        partF->type2 = 1;
        partA->parent = e;
        partB->parent = e;
        partC->parent = e;
        partD->parent = e;
        partE->parent = e;
        partF->parent = e;
        partA->child = partE;
        partB->child = partF;
        partC->child = partE;
        partD->child = partF;
        V(partA)->side = 0;
        V(partB)->side = 1;
        V(partA)->lockBit = 0x80;
        V(partB)->lockBit = 0x80;
        V(partA)->lockEntity = partC;
        V(partB)->lockEntity = partD;
        VL(partD)->lockBitIndex = 1;
        ObjPosCopy(e, partA);
        ObjPosCopy(e, partB);
        ObjPosCopyOfs32(e, partC, 0, -0x180000);
        ObjPosCopyOfs32(e, partD, 0, 0x180000);
        ObjPosCopyOfs32(e, partE, 0, -0x180000);
        ObjPosCopyOfs32(e, partF, 0, 0x180000);
        RegistObjWork(4, partA);
        RegistObjWork(4, partB);
        RegistObjWork(4, partC);
        RegistObjWork(4, partD);
        RegistObjWork(5, partE);
        RegistObjWork(5, partF);
        VCT(e)->chainBuilt = 2;
        VCT(e)->chainStep = 0;
        return TRUE;
    }
    return FALSE;
}

// Creates the four objects of the third stage (two levers, the flower and its stem manager). Returns 0 when there are
// not enough free work objects.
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

// Pulls a stem (kuki) from the manager e out to the flower: each of the four objects moves towards the one before by
// the speed in lockValue, and the petal is put on the flower.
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

// Creates the bursting piece (type 4) for a stem piece of a dead flower.
void kukiDieDemoSet(Entity *e) {
    Entity *obj = GetEnemyWork(0x2c);
    if (obj == NULL) {
        return;
    }
    obj->type = 4;
    obj->timer = e->timer;
    ObjPosCopy(e, obj);
}
