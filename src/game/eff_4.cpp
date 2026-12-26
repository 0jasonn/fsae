#include "engine/functions.h"
#include "global.h"
#include "game/eff.h"
#include "engine/screen_globals.h"

// eff_white_in_init, 0x0209ba50 (eff_white_in parked).

// eff_white_in_init(long) (0x0209ba50): adds a white in entry from 0x10000 downwards.
void eff_white_in_init(s32 speed) {
    EffWork *work;

    screenResources.effCount = 0;
    work = effwk_add();
    work->kind = 7;
    work->level = 0x10000;
    work->speed = -speed;
    screenFlags.brightness = work->level >> 12;
}
