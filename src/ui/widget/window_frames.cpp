#include "types.h"
#include "ui/widget/pane.h"
#include "ui/widget/pane_calc.h"
#include "ui/widget/pane_e_api.h"

// Reads the size of the picture of one window part
static inline void Window_readTileSize(s16 *tile, const PaneItem *item) {
    const u16 *data = *(const u16 **)item->source;
    s16 w = data[0];
    s16 h = data[1];
    tile[0] = w;
    tile[1] = h;
}

// Window_drawSingleFrame(self, buffer, ofs, items, extents) (0x020b5ec4, provisional name): slot 5 of the Window vtable (drawSingleFrame).
// Draws the four sides of a frame built from the one picture of the window: each part is computed from the pane
// rectangle and the extents, its texture base is taken from the scale record of that side
void Window_drawSingleFrame(Pane *self, void *buffer, const s16 *ofs, const PaneItem *items, const s16 *extents) {
    s16 tile[2];
    s16 scaled[2];
    s16 pos[2];
    s16 size[2];

    const u16 *data = *(const u16 **)items[0].source;
    s16 w = data[0];
    s16 h = data[1];
    tile[0] = w;
    scaled[0] = 0;
    scaled[1] = 0;
    pos[0] = 0;
    pos[1] = 0;
    size[0] = 0;
    size[1] = 0;
    tile[1] = h;
    {
        s16 origin[2];
        s16 selfSize[2];
        selfSize[0] = self->sizeX;
        selfSize[1] = self->sizeY;
        origin[0] = ofs[0];
        origin[1] = ofs[1];
        Pane_calcRectPair(pos, size, origin, selfSize, extents);
    }
    {
        Point partPos;
        Point partSize;
        Point partBase;
        PaneScaleParam *scale = PaneScale_get(0);
        Pane_tailCallCalc(scaled, size, tile, scale);
        partBase.x = scaled[0];
        partBase.y = scaled[1];
        partSize.x = size[0];
        partSize.y = size[1];
        partPos.x = pos[0];
        partPos.y = pos[1];
        TileBuffer_blitMapRect(buffer, partPos, partSize, &items[0].source, partBase, scale);
    }
    Pane_calcRightRect(pos, size, ofs, &self->sizeX, extents);
    {
        Point partPos;
        Point partSize;
        Point partBase;
        PaneScaleParam *scale = PaneScale_get(1);
        Pane_calcScaledBaseWithContext(scaled, size, tile, scale);
        partBase.x = scaled[0];
        partBase.y = scaled[1];
        partSize.x = size[0];
        partSize.y = size[1];
        partPos.x = pos[0];
        partPos.y = pos[1];
        TileBuffer_blitMapRect(buffer, partPos, partSize, &items[0].source, partBase, scale);
    }
    Pane_calcRectSum(pos, size, ofs, &self->sizeX, extents);
    {
        Point partPos;
        Point partSize;
        Point partBase;
        PaneScaleParam *scale = PaneScale_get(4);
        Pane_calcScaledX(scaled, size, tile, scale);
        partBase.x = scaled[0];
        partBase.y = scaled[1];
        partSize.x = size[0];
        partSize.y = size[1];
        partPos.x = pos[0];
        partPos.y = pos[1];
        TileBuffer_blitMapRect(buffer, partPos, partSize, &items[0].source, partBase, scale);
    }
    Pane_calcRectOffset(pos, size, ofs, &self->sizeX, extents);
    {
        Point partPos;
        Point partSize;
        Point partBase;
        PaneScaleParam *scale = PaneScale_get(2);
        Pane_calcScaledY(scaled, size, tile, scale);
        partBase.x = scaled[0];
        partBase.y = scaled[1];
        partSize.x = size[0];
        partSize.y = size[1];
        partPos.x = pos[0];
        partPos.y = pos[1];
        TileBuffer_blitMapRect(buffer, partPos, partSize, &items[0].source, partBase, scale);
    }
}

// Window_drawQuadFrame(self, buffer, ofs, items, extents) (0x020b6158, provisional name): slot 6 of the Window vtable (drawQuadFrame).
// Draws the four parts of a frame, each from its own picture and scale record (item kind)
void Window_drawQuadFrame(Pane *self, void *buffer, const s16 *ofs, const PaneItem *items, const s16 *extents) {
    s16 scaled[2];
    s16 pos[2];
    s16 size[2];

    scaled[0] = 0;
    scaled[1] = 0;
    pos[0] = 0;
    pos[1] = 0;
    size[0] = 0;
    size[1] = 0;
    {
        s16 origin[2];
        s16 selfSize[2];
        selfSize[0] = self->sizeX;
        selfSize[1] = self->sizeY;
        origin[0] = ofs[0];
        origin[1] = ofs[1];
        Pane_calcRectPair(pos, size, origin, selfSize, extents);
    }
    {
        s16 tile[2];
        Point partPos;
        Point partSize;
        Point partBase;
        PaneScaleParam *scale = PaneScale_get(items[0].kind);
        Window_readTileSize(tile, &items[0]);
        Pane_tailCallCalc(scaled, size, tile, scale);
        partBase.x = scaled[0];
        partBase.y = scaled[1];
        partSize.x = size[0];
        partSize.y = size[1];
        partPos.x = pos[0];
        partPos.y = pos[1];
        TileBuffer_blitMapRect(buffer, partPos, partSize, &items[0].source, partBase, scale);
    }
    Pane_calcRightRect(pos, size, ofs, &self->sizeX, extents);
    {
        s16 tile[2];
        Point partPos;
        Point partSize;
        Point partBase;
        PaneScaleParam *scale = PaneScale_get(items[1].kind);
        Window_readTileSize(tile, &items[1]);
        Pane_calcScaledBaseWithContext(scaled, size, tile, scale);
        partBase.x = scaled[0];
        partBase.y = scaled[1];
        partSize.x = size[0];
        partSize.y = size[1];
        partPos.x = pos[0];
        partPos.y = pos[1];
        TileBuffer_blitMapRect(buffer, partPos, partSize, &items[1].source, partBase, scale);
    }
    Pane_calcRectSum(pos, size, ofs, &self->sizeX, extents);
    {
        s16 tile[2];
        Point partPos;
        Point partSize;
        Point partBase;
        PaneScaleParam *scale = PaneScale_get(items[3].kind);
        Window_readTileSize(tile, &items[3]);
        Pane_calcScaledX(scaled, size, tile, scale);
        partBase.x = scaled[0];
        partBase.y = scaled[1];
        partSize.x = size[0];
        partSize.y = size[1];
        partPos.x = pos[0];
        partPos.y = pos[1];
        TileBuffer_blitMapRect(buffer, partPos, partSize, &items[3].source, partBase, scale);
    }
    Pane_calcRectOffset(pos, size, ofs, &self->sizeX, extents);
    {
        s16 tile[2];
        Point partPos;
        Point partSize;
        Point partBase;
        PaneScaleParam *scale = PaneScale_get(items[2].kind);
        Window_readTileSize(tile, &items[2]);
        Pane_calcScaledY(scaled, size, tile, scale);
        partBase.x = scaled[0];
        partBase.y = scaled[1];
        partSize.x = size[0];
        partSize.y = size[1];
        partPos.x = pos[0];
        partPos.y = pos[1];
        TileBuffer_blitMapRect(buffer, partPos, partSize, &items[2].source, partBase, scale);
    }
}
