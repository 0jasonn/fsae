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

extern "C" {
void TileBuffer_fillRect(void *self, s16 *pos, s16 *size, u16 value);
void ClipRectToBounds(Rect *clip, const Point *pos, const Point *size, const Rect *bounds);
}

#endif
