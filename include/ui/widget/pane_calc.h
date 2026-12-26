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
void Pane_calcRectOffset(s16 *outA, s16 *outB, const s16 *origin, const s16 *size, const s16 *inset);
void Pane_calcRectSum(s16 *outA, s16 *outB, const s16 *origin, const s16 *size, const s16 *inset);
void Pane_calcRightRect(s16 *outA, s16 *outB, const s16 *origin, const s16 *size, const s16 *inset);
void Pane_calcScaledBaseWithContext(s16 *out, void *unused, const s16 *scale, const PaneScaleParam *param);
PaneScaleParam *PaneScale_get(u32 index);
void Pane_calcScaledBase(s16 *out, const s16 *scale, const PaneScaleParam *param);
void Pane_calcScaledX(s16 *out, const s16 *a, const s16 *scale, const PaneScaleParam *param);
void Pane_calcScaledY(s16 *out, const s16 *a, const s16 *scale, const PaneScaleParam *param);
// Draws the tile map source of items into the tile buffer, repeated or clamped as the scale record says
void TileBuffer_blitMapRect(void *buffer, const Point &ofs, const Point &size, u32 *const *items, const Point &base,
                   const PaneScaleParam *scale);
}

#endif
