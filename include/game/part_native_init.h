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

// Set-up functions of the frames (entry 7 of the info rows of a frame record, FRAME_INFO_). In the original each of
// them is named native_init and stands in the file of its frame (src/game/frameXX.cpp).
void frame2c_native_init(u8 param);
void frame1f_native_init(u8 param);
void frame20_native_init(u8 param);
void frame21_native_init(u8 param);
void frame29_native_init(u8 param);
void frame5b_native_init(u8 param);
void frame49_native_init(u8 param);
void frame4a_native_init(u8 param);
void frame4b_native_init(u8 param);
void frame54_native_init(u8 param);
void frame55_native_init(u8 param);
void frame42_native_init(u8 param);
void frame35_native_init(u8 param);
void frame39_native_init(u8 param);
void frame18_native_init(u8 param);
void frame10_native_init(u8 param);
void frame0d_native_init(u8 param);
void frame14_native_init(u8 param);
void frame16_native_init(u8 param);
void frame17_native_init(u8 param);

#endif
