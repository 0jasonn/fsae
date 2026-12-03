#ifndef ENGINE_TILEMAP_FILL_H
#define ENGINE_TILEMAP_FILL_H

#include "types.h"

// Fills an 8-bit tile map using halfword stores. stride is measured in bytes.
extern "C" void func_020c60b8(void *dest, s32 width, s32 height, s32 stride, u32 tile);

#endif
