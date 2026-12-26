#ifndef GAME_BGINIT_H
#define GAME_BGINIT_H

#include "engine/functions.h"

// Background scroll/animation initialisation (original BgInit()), 0x02021a10.
void BgInit(void);

// Layer buffers bgBuffLayer1 / bgBuffLayer2; BgInit points them at displayState.bg[2] / bg[1].
#include "engine/bg_buff.h"
extern u32 bgAnmSlots[]; // background animation slots, 8 x 8 bytes (first word cleared)

#endif
