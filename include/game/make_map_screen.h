#ifndef GAME_MAKE_MAP_SCREEN_H
#define GAME_MAKE_MAP_SCREEN_H

#include "engine/bg_buff.h"

// MakeMapScreen has no C++ name in the original (plain symbol); src/engine/frame_set.cpp declares it as (const void *, void *).
extern "C" {
void MakeMapScreen(u16 *map, BG_BUFF_ *buffer);
}

#endif
