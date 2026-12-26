#include "engine/functions.h"
#include "ui/widget/pane_calc.h"
#include "knife/message/tilebuf.h"
#include "ui/widget/tile_record.h"

// TileBuffer_blitMap (0x020b771c): copies the present tiles of a tile map source into the tile buffer at pos. The
// source size gives the rectangle, which is clipped to the buffer bounds (self+8); tiles without bit 15 are skipped.
void TileBuffer_blitMap(void *self, s16 *pos, void **src) {
    Rect clip;
    Point posCopy;
    Point sizeCopy;
    s16 cell[2];
    TileMapWork map;
    u16 tile;
    TileMapWork *mapPtr;
    s16 row;
    TileRecord *rec;
    u16 *rowData;
    s16 col;

    rec = *(TileRecord **)*src;
    u16 width = rec->width;
    u16 height = rec->height;
    sizeCopy.x = width;
    sizeCopy.y = height;
    posCopy.x = pos[0];
    posCopy.y = pos[1];
    ClipRectToBounds(&clip, &posCopy, &sizeCopy, (const Rect *)((u8 *)self + 8));
    if ((s16)(clip.right - clip.left) == 0) {
        return;
    }
    map.vtbl = &tileBuffer_tileMapVtable;
    map.unk_04 = 0;
    map.unk_08 = 0;
    map.unk_0c = 0;
    map.unk_0e = 0;
    map.unk_10 = 0;
    map.unk_14 = 0;
    mapPtr = (TileMapWork *)TileMap_setupFromSrc(&map, src);
    for (row = clip.top; row < clip.bottom; row++) {
        rowData = TileBuffer_getRow(self, (s16)(pos[1] + row));
        for (col = clip.left; col < clip.right; col++) {
            cell[0] = col;
            cell[1] = row;
            tile = ((TileMapObj *)mapPtr)->getCell(cell);
            if (tile & 0x8000) {
                rowData[pos[0] + col] = tile;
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

static inline void Point_copy(Point *dst, const Point &src) {
    dst->x = src.x;
    dst->y = src.y;
}

// The x (0) or y (1) component
static inline s16 Point_get(const Point &point, int axis) {
    return ((const s16 *)&point)[axis];
}

static inline void TileSize_set(TileSize *size, u16 w, u16 h) {
    size->w = w;
    size->h = h;
}

static inline u16 TileMap_getCell(TileMapWork *map, Point pos) {
    return ((TileMapObj *)map)->getCell((s16 *)&pos);
}

// TileBuffer_blitMapRect (0x020b786c): draws a tile map source into the rectangle ofs, size of the tile buffer. The scale record gives the
// source axis that follows the columns and the step along each source axis; base is the source position of the first tile and
// positions outside the source are clamped to its edge. Tiles without bit 15 are skipped.
void TileBuffer_blitMapRect(void *buffer, const Point &ofs, const Point &size, u32 *const *items, const Point &base,
                   const PaneScaleParam *scale) {
    Rect clip;
    TileSize tileSize;
    s16 stepA;
    u16 *rowData;
    s16 cell[2];
    s16 stepB;
    TileMapWork *mapPtr;
    s16 x;
    Point posCopy;
    Point sizeCopy;
    TileMapWork map;
    int col;

    Point_copy(&sizeCopy, size);
    Point_copy(&posCopy, ofs);
    ClipRectToBounds(&clip, &posCopy, &sizeCopy, (const Rect *)((u8 *)buffer + 8));
    if ((s16)(clip.right - clip.left) == 0) {
        return;
    }

    const int a = scale->index != 0;
    const int b = a ^ 1;
    const TileRecord *rec = (TileRecord *)**items;
    TileSize_set(&tileSize, rec->width, rec->height);
    const s16 maxA = ((s16 *)&tileSize)[a] - 1;
    const s16 maxB = ((s16 *)&tileSize)[b] - 1;
    stepA = scale->span[a];
    stepB = scale->span[b];
    const s16 posA = Point_get(base, a) + clip.left * stepA;
    s16 posB = Point_get(base, b) + clip.top * stepB;
    cell[0] = 0;
    cell[1] = 0;

    map.vtbl = &tileBuffer_tileMapVtable;
    map.unk_04 = 0;
    map.unk_08 = 0;
    map.unk_0c = 0;
    map.unk_0e = 0;
    map.unk_10 = 0;
    map.unk_14 = 0;
    mapPtr = (TileMapWork *)TileMap_setupFromSrc(&map, (void **)items);
    for (s16 row = clip.top; row < clip.bottom; row++, posB += stepB) {
        rowData = TileBuffer_getRow(buffer, (s16)(ofs.y + row));
        cell[b] = Tile_min(Tile_max(posB, 0), maxB);
        x = posA;
        for (col = clip.left; col < clip.right; col++) {
            cell[a] = Tile_min(Tile_max(x, 0), maxA);
            u16 tile = TileMap_getCell(mapPtr, *(const Point *)cell);
            if (tile & 0x8000) {
                rowData[ofs.x + col] = tile;
            }
            x += stepA;
        }
    }
}
