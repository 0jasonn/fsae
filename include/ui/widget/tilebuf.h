#ifndef UI_WIDGET_TILEBUF_H
#define UI_WIDGET_TILEBUF_H

// Tile buffer helpers near 0x020b73b8 (provisional names).

#include "engine/functions.h"

struct Point {
    s16 x;
    s16 y;
};

struct Rect {
    s16 left;
    s16 top;
    s16 right;
    s16 bottom;
};

extern "C" {
void TileBuffer_fillRect(void *self, s16 *pos, s16 *size, u16 value);
void func_020b7488(Rect *clip, const Point *pos, const Point *size, const Rect *bounds);
}

#endif
