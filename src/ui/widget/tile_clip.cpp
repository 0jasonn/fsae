#include "ui/widget/tilebuf.h"
// Writes to out the part of rect that lies in the area of size at origin, relative to origin; all zero when they do not
// overlap.
extern "C" void ClipRectToBounds(Rect *out, const Point *origin, const Point *size, const Rect *rect) {
    s32 ox = origin->x;
    s32 x0 = rect->left;
    s32 left = 0;
    out->left = 0;
    out->top = 0;
    out->right = 0;
    out->bottom = 0;
    x0 -= ox;
    if (x0 >= 0) left = x0;
    s32 x1 = rect->right - ox;
    s32 right = size->x;
    if (x1 <= right) right = x1;
    if (left >= right) return;
    s32 oy = origin->y;
    s32 bottom = size->y;
    s32 y0 = rect->top - oy;
    if (y0 < 0) y0 = 0;
    s32 y1 = rect->bottom - oy;
    if (y1 <= bottom) bottom = y1;
    if (y0 < bottom) {
        out->left = left;
        out->right = right;
        out->top = y0;
        out->bottom = bottom;
    }
}
