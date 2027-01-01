#ifndef UI_WIDGET_PANE_CALC_H
#define UI_WIDGET_PANE_CALC_H

// Parameters of the scaled rectangle helpers (Pane_calcScaledX and Pane_calcScaledY).
// The record is read as bytes: base[k] at +0, span[k] at +2, and the index at +4.

#include "types.h"
#include "ui/widget/tilebuf.h"

typedef struct PaneScaleParam {
    s8 base[2];   // 0x00: base value of each of the two axis entries
    s8 span[2];   // 0x02: span value of each entry
    u8 index;     // 0x04: the entry written first (0 or 1, any nonzero value counts as 1)
} PaneScaleParam;

extern "C" {
void Pane_calcRectOffset(Point *outA, Point *outB, const Point &origin, const Point &size, const s16 *inset);
void Pane_calcRectSum(Point *outA, Point *outB, const Point &origin, const Point &size, const s16 *inset);
void Pane_calcRightRect(Point *outA, Point *outB, const Point &origin, const Point &size, const s16 *inset);
void Pane_calcScaledBaseWithContext(Point *base, const Point &partSize, const Point &picture, const PaneScaleParam *param);
PaneScaleParam *PaneScale_get(u32 index);
void Pane_calcScaledBase(Point *base, const Point &picture, const PaneScaleParam *param);
void Pane_calcScaledX(Point *base, const Point &partSize, const Point &picture, const PaneScaleParam *param);
void Pane_calcScaledY(Point *base, const Point &partSize, const Point &picture, const PaneScaleParam *param);
// Draws the tile map source of items into the tile buffer, repeated or clamped as the scale record says
void TileBuffer_blitMapRect(void *buffer, const Point ofs, const Point size, u32 *const *items, const Point base,
                   const PaneScaleParam *scale);
}

// Size of the picture at source: the first two halfwords of its data
static inline Point Picture_getSize(u32 *const source) {
    const u16 *picture = *(const u16 **)source;
    return Point(picture[0], picture[1]);
}

#endif
