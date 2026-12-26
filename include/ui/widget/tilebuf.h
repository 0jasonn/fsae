#ifndef UI_WIDGET_TILEBUF_H
#define UI_WIDGET_TILEBUF_H

// Tile buffer helpers near 0x020b73b8 (provisional names).

#include "engine/functions.h"

struct Point {
    s16 x;
    s16 y;

    Point() {}
    Point(int px, int py) {
        x = px;
        y = py;
    }
    Point(const Point &other) : x(other.x), y(other.y) {}
};

struct Rect {
    s16 left;
    s16 top;
    s16 right;
    s16 bottom;

    Rect() {}
    Rect(s16 x, s16 y, s16 width, s16 height) {
        left = x;
        top = y;
        right = x + width;
        bottom = y + height;
    }
    s16 width() const { return right - left; }
    // Both edges are inside
    BOOL contains(Point point) const {
        return left <= point.x && point.x <= right && top <= point.y && point.y <= bottom;
    }
};

// Screen map the pane system draws into: the part that may be drawn and the tiles (rows wrap at height, a power of two)
struct TileBuffer {
    u8 unk_00[8];
    Rect bounds; // 0x08
    u16 *tiles;  // 0x10
    s16 width;   // 0x14: tiles per row
    s16 height;  // 0x16
};

extern "C" {
void TileBuffer_fillRect(void *self, s16 *pos, s16 *size, u16 value);
void ClipRectToBounds(Rect *clip, const Point *pos, const Point *size, const Rect *bounds);
}

#endif
