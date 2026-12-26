#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"

// effect_rock.cpp: 0x0206e5fc .. 0x0206e87c, 3 functions. Address -> name:
//   0x0206e5fc effect_rock, 0x0206e618 effect_rock_init, 0x0206e688 effect_rock_move

// effect_rock family (module effect_rock), 0x0206e5fc .. 0x0206e618 (dispatcher) and 0x0206e618 .. 0x0206e688 (init).
// Address -> name: 0x0206e5fc effect_rock, 0x0206e618 effect_rock_init, 0x0206e688 effect_rock_move

// Action table of effect_rock, effectRockTable
extern const EntityFunc effectRockTable[];

void effect_rock(Entity *e) {
    effectRockTable[e->action](e);
}

void effect_rock_init(Entity *e) {
    u8 action = e->action;

    e->action = action + 1;
    e->spriteSettings.drawList = 3;
    e->spriteSettings.oamPriority = 1;
    e->timer = 0;
    e->subtimer = 0;
    effectPhaseTable[e->type2] = e->timer - 10;
    e->x.HALF.HI = 0xe0;
    e->y.HALF.HI = 0x40;
    if (e->type2 == 7) {
        e->x.HALF.HI = 0xff;
    }
    InitAnimationForceUpdate(e, e->type);
}

// effect_rock_move (0x0206e688), original name effect_rock_move(OBJ_WORK_*). Module effect_rock.
// effectPhaseTable[type2] counts the frames of the rock, the position of the object follows it.

void effect_rock_move(Entity *e) {
    s32 phase;

    e->spriteIndex = 0xb1;
    e->spriteSettings.basePalette = 7;
    e->spriteSettings.palette = e->spriteSettings.basePalette;
    switch (e->type2) {
    case 0:
        phase = effectPhaseTable[e->type2] + 1;
        effectPhaseTable[e->type2] = phase;
        e->x.HALF.HI = 0xe4 - phase / 2;
        e->y.HALF.HI = 0x4e + (effectPhaseTable[e->type2] * effectPhaseTable[e->type2]) / 20;
        if (effectPhaseTable[e->type2] > 20) {
            PutObjWork(e);
        }
        break;
    case 1:
        phase = effectPhaseTable[e->type2] + 1;
        effectPhaseTable[e->type2] = phase;
        e->x.HALF.HI = 0xee + phase / 2;
        e->y.HALF.HI = 0x52 + (effectPhaseTable[e->type2] * effectPhaseTable[e->type2]) / 10;
        if (effectPhaseTable[e->type2] > 15) {
            PutObjWork(e);
        }
        break;
    case 2:
        phase = effectPhaseTable[e->type2] + 1;
        effectPhaseTable[e->type2] = phase;
        e->x.HALF.HI = 0xea + phase / 3;
        e->y.HALF.HI = 0x4a + (effectPhaseTable[e->type2] * effectPhaseTable[e->type2]) / 30;
        if (effectPhaseTable[e->type2] > 20) {
            PutObjWork(e);
        }
        break;
    case 3:
        phase = effectPhaseTable[e->type2] + 1;
        effectPhaseTable[e->type2] = phase;
        e->x.HALF.HI = 0xe0 - phase / 3;
        e->y.HALF.HI = 0x4c + (effectPhaseTable[e->type2] * effectPhaseTable[e->type2]) / 30;
        if (effectPhaseTable[e->type2] > 15) {
            PutObjWork(e);
        }
        break;
    case 7:
        effectPhaseTable[e->type2] = effectPhaseTable[e->type2] + 1;
        if (effectPhaseTable[e->type2] > 0x5a) {
            PutObjWork(e);
        }
        return;
    default:
        break;
    }
    e->spriteSettings.draw = 1;
    UpdateAnimationSingleFrame(e);
}
