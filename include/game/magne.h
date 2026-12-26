#ifndef GAME_MAGNE_H
#define GAME_MAGNE_H

#include "types.h"
#include "engine/player.h"

// Per-player data used by the magnet shadow, indexed with stride 0x94 (the PlayerData size)
extern u8 data_0212cebf[]; // playerWork[i].magnetFlags: bit 0 keeps the shadow alive, bit 1 selects the sprite palette

#endif
