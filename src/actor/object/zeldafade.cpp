#include "engine/functions.h"
#include "global.h"
#include "engine/blend_request.h"
#include "game/keyclear_api.h"
#include "engine/misc.h"
#include "actor/object/zfade.h"

// Zelda fade module. Address -> name:
//   0x0205b67c ZeldaFadeSet (original name)
//   0x0205b6f0 ZeldaFadeFlagGet (dsd name ZeldaFadeFlagGet)
//   0x0205b700 ZeldaFadeFinish is in scratch/agentF/nonmatching/ZeldaFadeFinish.c

void ZeldaFadeSet(Entity *e, u32 index) {
    Entity *child;
    const ZeldaFadeEntry *entry;

    entry = &zeldaFadeTable[index];
    child = GetSetWork(0x3a, index & 0xff, 0);
    if (child != NULL) {
        child->parent = e;
        zeldaFadeFlag = 0;
    } else {
        zeldaFadeFlag = 1;
    }
    blendRequest.fadeRunning = 0;
    FadeSet(entry->paletteA & 0xff, entry->paletteB & 0xff);
}

u8 ZeldaFadeFlagGet(void) {
    return zeldaFadeFlag;
}

// Zelda fade module, 0x0205b700 ZeldaFadeFinish (original name; follows ZeldaFadeFlagGet in zeldafade.cpp)


void ZeldaFadeFinish(void) {
    StopEffectWindow();
    zeldaFadeFlag = 1;
    blendRequest.fadeRunning = 1;
    blendRequest.blendEnabled = 0;
}
