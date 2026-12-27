#include "engine/functions.h"
#include "global.h"
#include "engine/player.h"
#include "actor/object/set33_actions.h"

// Actor set33, the states of the lifted block: moving up, being thrown, flying and breaking apart.

// set33_liftup, 0x0206a7b8: moves up for subtimer frames, then jumps to the saved landing point and spawns a set-15
// object (type + 8) there.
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

// Throws the lifted platform: flags the riders selected by the timer bits and launches the actor upwards.
void set33_lift(Entity *e) {
    if (e->type2 == 0) {
        return;
    }
    if (e->timer & 1) {
        playerWork[0].stateParam = 1;
    }
    if (e->timer & 2) {
        playerWork[1].stateParam = 1;
    }
    if (e->timer & 4) {
        playerWork[2].stateParam = 1;
    }
    if (e->timer & 8) {
        playerWork[3].stateParam = 1;
    }
    e->action = 3;
    e->speed = set33SpeedTable[e->type];
    e->direction ^= 0x10;
    e->zVelocity = 0xc000;
    e->groundFxOffsetY = set33_fxOffsetYByType[e->type];
    EnqueueSFX(0xc);
}

// set33_throw, 0x0206a8e4: moves and falls; on landing hides the actor, breaks it apart and shakes the screen.
void set33_throw(Entity *e) {
    u8 nextAction;
    ProcessMovement2(e);
    UpdateCollisionLayer(e);
    if (!(e->layer & 0x8000)) {
        e->spriteSettings.oamPriority = 1;
        e->spriteSettings.drawList = e->spriteSettings.oamPriority;
    }
    if (UpdateGravity(e, 0x1000)) {
        return;
    }
    nextAction = 4;
    e->action = nextAction;
    e->spriteSettings.draw = 0;
    breakset(e);
    YureSet(0x1e, e->type);
}

extern const s8 set33_breakOffsets0[];
extern const s8 set33_breakOffsets1[];
extern const s8 set33_breakOffsets2[];
extern const u16 set33_breakItemTypes[];

// Spawns the break effects and sound for the size (type 0 to 2), then scatters 4 to 6 objects picked at random from
// set33_breakItemTypes around it.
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
        offsets = set33_breakOffsets0;
        SoundReqClipped(e, 0x6b);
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
        offsets = set33_breakOffsets1;
        SoundReqClipped(e, 0x6c);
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
        offsets = set33_breakOffsets2;
        SoundReqClipped(e, 0x6d);
        break;
    }
    for (; count >= 0; count--) {
        spawn = GetSetWork(zero, (u8)set33_breakItemTypes[Random() & 0x1f], 1);
        if (spawn != NULL) {
            spawn->direction = (Random() & 0x1f) | 0x80;
            ObjPosCopyOfs32(e, spawn, offsets[count * 2] << 16, offsets[count * 2 + 1] << 16);
        }
    }
}
