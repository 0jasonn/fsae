#include "engine/functions.h"
#include "global.h"
#include "actor/object/ss.h"

// Falling rock effect (module effect_rock).

// Action table of effect_rock, effectRockTable
extern const EntityFunc effectRockTable[];

// Runs the handler of the current action.
void effect_rock(Entity *e) {
    effectRockTable[e->action](e);
}

// Places the rock and starts animation type; the frame counter of type2 starts 10 frames below 0.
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

// Types 0 to 3 fall on their own curve, computed from the frame counter effectPhaseTable[type2], and are removed after
// 15 or 20 frames; type 7 is not drawn and only waits 0x5a frames.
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
