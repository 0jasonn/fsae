#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "actor/object/set33_actions.h"

// set33_lift.cpp: 0x0206a7b8 .. 0x0206ab6c, 4 functions. Address -> name:
//   0x0206a7b8 set33_liftup, 0x0206a830 set33_lift, 0x0206a8e4 set33_throw, 0x0206a964 breakset


// Actor fields of the Set33 family, file-local.
typedef struct Vars_Set33 {
    /* 00 */ u8 unk_00[0x68];
    /* 68 */ u16 savedX;
    /* 6a */ u16 savedY;
} Vars_Set33;

// set33_liftup, 0x0206a7b8
// set33_liftup, 0x0206a7b8
void set33_liftup(Entity *e) {
    Vars_Set33 *v = VARS(Vars_Set33, e);
    Entity *found;
    u8 subtimer;
    s32 z;
    MoveDir(e);
    e->z.WORD -= 0x8000;
    e->subtimer--;
    if (e->subtimer != 0) { return; }
    e->action = 2;
    e->x.HALF.HI = v->savedX;
    e->y.HALF.HI = v->savedY;
    e->z.HALF.HI = 2 - 0x12;
    found = GetSetWork(0xf, (u8)(e->type + 8), 0);
    if (found == 0) {
        return;
    }
    ObjPosCopy(e, found);
}

// Set33 actor (module set33). Address -> name:
//   0x0206a830 set33_lift (original name)

// Throws the lifted platform: flags the riders selected by the timer bits and launches the actor upwards.
void set33_lift(Entity *e) {
    if (e->type2 == 0) {
        return;
    }
    if (e->timer & 1) {
        playerWork[0].unk_39 = 1;
    }
    if (e->timer & 2) {
        playerWork[1].unk_39 = 1;
    }
    if (e->timer & 4) {
        playerWork[2].unk_39 = 1;
    }
    if (e->timer & 8) {
        playerWork[3].unk_39 = 1;
    }
    e->action = 3;
    e->speed = set33SpeedTable[e->type];
    e->direction ^= 0x10;
    e->zVelocity = 0xc000;
    e->unk_2e = set33Unk2eTable[e->type];
    EnqueueSFX(0xc);
}

// Actor fields of the Set33 family, file-local.

// set33_throw, 0x0206a8e4
void set33_throw(Entity *e) {
    u8 nextAction;
    func_020847c8(e);
    func_0208af0c(e);
    if (!(e->layer & 0x8000)) {
        e->spriteSettings.b30 = 1;
        e->spriteSettings.b14 = e->spriteSettings.b30;
    }
    if (UpdateGravity(e, 0x1000)) {
        return;
    }
    nextAction = 4;
    e->action = nextAction;
    e->spriteSettings.b0 = 0;
    breakset(e);
    YureSet(0x1e, e->type);
}

extern const s8 data_020da86a[];
extern const s8 data_020da872[];
extern const s8 data_020da87c[];
extern const u16 data_020da8d4[];

void breakset(Entity *e) {
    Entity *spawn;
    const s8 *offsets;
    s16 count;
    u8 zero = 0;
    switch (e->type) {
    case 0:
        spawn = GetSetWork(0xf, 0xe, zero);
        if (spawn != NULL) {
            ObjPosCopy(e, spawn);
        }
        count = 3;
        offsets = data_020da86a;
        func_02085f98(e, 0x6b);
        break;
    case 1:
        spawn = GetSetWork(0xf, 0xe, zero);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, zero, 0x80000);
        }
        spawn = GetSetWork(0xf, 0xe, zero);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, zero, zero - 0x80000);
        }
        count = 4;
        offsets = data_020da872;
        func_02085f98(e, 0x6c);
        break;
    case 2:
        spawn = GetSetWork(0xf, 0xe, zero);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, -0x100000, -0x100000);
        }
        spawn = GetSetWork(0xf, 0xe, zero);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, -0x100000, 0x100000);
        }
        spawn = GetSetWork(0xf, 0xe, 0);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, 0x100000, -0x100000);
        }
        spawn = GetSetWork(0xf, 0xe, 0);
        if (spawn != NULL) {
            ObjPosCopyOfs32(e, spawn, 0x100000, 0x100000);
        }
        count = 5;
        offsets = data_020da87c;
        func_02085f98(e, 0x6d);
        break;
    }
    for (; count >= 0; count--) {
        spawn = GetSetWork(zero, (u8)data_020da8d4[Random() & 0x1f], 1);
        if (spawn != NULL) {
            spawn->direction = (Random() & 0x1f) | 0x80;
            ObjPosCopyOfs32(e, spawn, offsets[count * 2] << 16, offsets[count * 2 + 1] << 16);
        }
    }
}
