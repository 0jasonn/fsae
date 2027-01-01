#ifndef GAME_PART_NATIVE_INIT_H
#define GAME_PART_NATIVE_INIT_H

#include "types.h"

// Set-up function of a room part (entry 7 of its info rows, called by nativeInitialize). In the original each of them is
// named native_init and stands in the file of its part (src/game/partXX.cpp).
void part05_native_init(u8 param);
void part07_native_init(u8 param);
void part18_native_init(u8 param);
void part1a_native_init(u8 param);
void part30_native_init(u8 param);
void part32_native_init(u8 param);
void part4f_native_init(u8 param);
void part60_native_init(u8 param);
void part71_native_init(u8 param);

#endif
