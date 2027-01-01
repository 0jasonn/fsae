#include "engine/functions.h"
#include "ui/widget/pane_calc.h"
#include "knife/message/tilebuf.h"
#include "ui/widget/texel_picker.h"
#include "ui/widget/tile_record.h"

using ntmv::m2d::detail::TexelPicker;

// TileBuffer_blitMap (0x020b771c): copies the present tiles of a tile map source into the tile buffer at pos. The
// source size gives the rectangle, which is clipped to the buffer bounds (self+8); tiles without bit 15 are skipped.
void TileBuffer_blitMap(void *self, Point pos, void **src) {
    Rect clip;
    u16 tile;
    TexelPicker *mapPtr;
    s16 row;
    TileRecord *rec;
    u16 *rowData;
    s16 col;

    rec = *(TileRecord **)*src;
    u16 width = rec->width;
    u16 height = rec->height;
    ClipRectToBounds(&clip, pos, Point(width, height), &((TileBuffer *)self)->bounds);
    if ((s16)(clip.right - clip.left) == 0) {
        return;
    }
    TexelPicker map;
    mapPtr = TexelPicker_create(&map, src);
    for (row = clip.top; row < clip.bottom; row++) {
        rowData = TileBuffer_getRow(self, (s16)(pos.y + row));
        for (col = clip.left; col < clip.right; col++) {
            tile = mapPtr->pick(Point(col, row));
            if (tile & 0x8000) {
                rowData[pos.x + col] = tile;
            }
        }
    }
}

static inline s16 Tile_max(s16 a, s16 b) {
    return a > b ? a : b;
}

static inline s16 Tile_min(s16 a, s16 b) {
    return a > b ? b : a;
}

// TileBuffer_blitMapRect (0x020b786c): draws a tile map source into the rectangle ofs, size of the tile buffer. The scale record gives the
// source axis that follows the columns and the step along each source axis; base is the source position of the first tile and
// positions outside the source are clamped to its edge. Tiles without bit 15 are skipped.
void TileBuffer_blitMapRect(void *buffer, const Point ofs, const Point size, u32 *const *items, const Point base,
                   const PaneScaleParam *scale) {
    Rect clip;
    s16 stepA;
    u16 *rowData;
    s16 stepB;
    TexelPicker *mapPtr;
    s16 x;
    int col;

    ClipRectToBounds(&clip, ofs, size, &((TileBuffer *)buffer)->bounds);
    if ((s16)(clip.right - clip.left) == 0) {
        return;
    }

    const int a = scale->index != 0;
    const int b = a ^ 1;
    const Point tileSize = Picture_getSize(*items);
    const s16 maxA = tileSize[a] - 1;
    const s16 maxB = tileSize[b] - 1;
    stepA = scale->span[a];
    stepB = scale->span[b];
    const s16 posA = base[a] + clip.left * stepA;
    s16 posB = base[b] + clip.top * stepB;
    Point cell(0, 0);

    TexelPicker map;
    mapPtr = TexelPicker_create(&map, (void **)items);
    for (s16 row = clip.top; row < clip.bottom; row++, posB += stepB) {
        rowData = TileBuffer_getRow(buffer, (s16)(ofs.y + row));
        cell[b] = Tile_min(Tile_max(posB, 0), maxB);
        x = posA;
        for (col = clip.left; col < clip.right; col++) {
            cell[a] = Tile_min(Tile_max(x, 0), maxA);
            u16 tile = mapPtr->pick(cell);
            if (tile & 0x8000) {
                rowData[ofs.x + col] = tile;
            }
            x += stepA;
        }
    }
}
