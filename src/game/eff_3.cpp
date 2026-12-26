#include "engine/functions.h"
#include "global.h"
#include "game/eff.h"
#include "engine/screen_globals.h"

// eff_white_out_init, 0x0209b9cc (eff_white_out parked).

// eff_white_out_init(long) (0x0209b9cc): adds a white out entry from 0 upwards.
void eff_white_out_init(s32 speed) {
    EffWork *work;

    screenResources.effCount = 0;
    work = effwk_add();
    work->kind = 6;
    work->level = 0;
    work->speed = speed;
    screenFlags.brightness = work->level >> 12;
}
