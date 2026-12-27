#ifndef GAME_IROYUKA_2_H
#define GAME_IROYUKA_2_H

#include "engine/functions.h"

// Copies a block to VRAM during VBlank (original SetDataVBlank(void const*, void*, unsigned long), 0x02029d88)
void SetDataVBlank(const void *src, void *dst, u32 size);
#include "game/iroyuka.h"

#endif
