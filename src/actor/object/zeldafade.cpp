#include "engine/functions.h"
#include "global.h"
#include "engine/blend_request.h"
#include "game/keyclear_api.h"
#include "engine/misc.h"
#include "actor/object/zfade.h"

// The zelda fade: a fade with a window effect and the flag that says it is done.

// Starts the fade of the given table entry around the actor: creates the window effect (set actor 0x3a), clears the
// done flag (sets it when no object is free) and fades the palettes.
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

// Returns the done flag of the zelda fade.
u8 ZeldaFadeFlagGet(void) {
    return zeldaFadeFlag;
}

// Ends the zelda fade: stops the effect window and sets the done flag.
void ZeldaFadeFinish(void) {
    StopEffectWindow();
    zeldaFadeFlag = 1;
    blendRequest.fadeRunning = 1;
    blendRequest.blendEnabled = 0;
}
