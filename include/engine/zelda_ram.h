#ifndef ENGINE_ZELDA_RAM_H
#define ENGINE_ZELDA_RAM_H

#include "types.h"

// 0x020826b0, src/game/zelda_ram_initialize.cpp (original ZeldaRamInitialize(), C++ linkage); 1 when the save header is
// valid.
s32 ZeldaRamInitialize(void);

#endif
