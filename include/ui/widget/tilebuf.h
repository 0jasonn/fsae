#ifndef UI_WIDGET_TILEBUF_H
#define UI_WIDGET_TILEBUF_H

// Tile buffer helpers near 0x020b73b8 (provisional names).

#include "engine/functions.h"

struct Point {
    s16 x;
    s16 y;

    Point() {}
    Point &operator+=(Point other) {
        x += other.x;
        y += other.y;
        return *this;
    }
    Point(s16 px, s16 py) {
        x = px;
        y = py;
    }
    Point(const Point &other) : x(other.x), y(other.y) {}

    // The coordinate of an axis: 0 is x, 1 is y
    s16 &operator[](int axis) { return (&x)[axis]; }
    const s16 &operator[](int axis) const { return (&x)[axis]; }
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
void TileBuffer_fillRect(void *self, Point pos, Point size, u16 value);
void ClipRectToBounds(Rect *clip, Point pos, Point size, const Rect *bounds);
}

#endif
