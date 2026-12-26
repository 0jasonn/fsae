#ifndef GAME_AREA_ORIGIN_H
#define GAME_AREA_ORIGIN_H

#include "types.h"

// Pixel position of each area of the floor, as (x, y) pairs indexed by [area * 2] (Entity.areaIndex). frame_load sets area 0
// to (0, 0) and area 1 to the start cell of the frame. The y half has its own symbol, the code loads it separately.
extern u16 areaOrigins[];
extern u16 areaOriginsY[]; // = &areaOrigins[1]

typedef struct AreaOffset {
    u16 x;
    u16 y;
} AreaOffset;

#endif
