#include "engine/functions.h"
#include "global.h"
#include "actor/object/set40.h"

// Set40 family (module set40), 0x0206bce4 .. 0x0206bec4.
// Address -> name: 0x0206bce4 Set40, 0x0206bd70 set40_init

void Set40(Entity *e) {
    Vars_Set40 *v = VARS(Vars_Set40, e);

    switch (v->mode) {
    case 0:
        set40Table[e->action](e);
        func_02085d78(e);
        set40Slots[v->slot] = v->value;
        break;
    case 1:
        set40AltTable[e->action](e);
        break;
    case 2:
        if (e->action == 0) {
            nemoto_init(e);
        }
        break;
    }
}

// set40_init, 0x0206bd70: allocates the two helper objects (a lift object with mode 1 and a setup object with
// mode 2, both of kind 6, id 0x40), places the actor with the offset of its type and takes its slot and timer.
void set40_init(Entity *e) {
    Entity *lift;
    Entity *setup;
    lift = GetObjWork();
    if (lift == NULL) {
        return;
    }
    setup = GetObjWork2(lift);
    if (setup == NULL) {
        return;
    }
    lift->objKind = 6;
    setup->objKind = 6;
    lift->objId = 0x40;
    setup->objId = 0x40;
    lift->type = e->type;
    setup->type = e->type;
    lift->parent = e;
    setup->parent = e;
    VARS(Vars_Set40, lift)->mode = 1;
    VARS(Vars_Set40, setup)->mode = 2;
    ObjPosCopy(e, setup);
    setup->layer = 3 | e->layer;
    RegistObjWork(6, lift);
    RegistObjWork(6, setup);
    e->spriteSettings.draw = 1;
    e->speed = 0x80;
    e->action = 1;
    if (e->type & 1) {
        e->hitbox = set40HitboxOdd;
    } else {
        e->hitbox = set40HitboxEven;
    }
    e->carryFlags = 1;
    e->x.HALF.HI += set40OffsetTable[2 * e->type];
    VARS(Vars_Set40, e)->savedX = e->x.HALF.HI;
    e->y.HALF.HI += set40OffsetTable[e->type * 2 + 1];
    VARS(Vars_Set40, e)->savedY = e->y.HALF.HI;
    ObjPosCopy(e, lift);
    lift->layer = e->layer;
    VARS(Vars_Set40, e)->timerValue = set40TimerTable[e->timer];
    VARS(Vars_Set40, e)->slot = e->type2;
    InitAnimationForceUpdate(e, e->type);
}

// Set40 family (module set40), 0x0206bec4 .. 0x0206bf28.
// Address -> name: 0x0206bec4 set40_move, 0x0206befc set40_lift

void set40_move(Entity *e) {
    RegisterCarryEntity(e);
    if (VARS(Vars_Set40, e)->value == 0) {
        return;
    }
    e->direction = e->type << 3;
    MoveDir(e);
    nemoto_setdist(e);
}

void set40_lift(Entity *e) {
    ObjHippariCheck(e);
    set40LiftTable[e->subAction - 5](e);
}
