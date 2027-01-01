#include "engine/functions.h"
#include "types.h"
#include "engine/heap_vcall.h"
#include "ui/widget/pane.h"
#include "ui/widget/pane_calc.h"
#include "ui/widget/tilebuf.h"

// ntmv::m2d::Window, a pane with a filled rectangle and a frame: the rectangles of the frame parts, the list of the part
// pictures, and drawing. (Provisional function names.)

// Width of the frame on each side
struct WindowExtents { s16 left, right, top, bottom; };

extern "C" {
void Pane_calcRectPair(s16 *outA, s16 *outB, const s16 *a, const s16 *b, const s16 *c);
void Pane_tailCallCalc(void *self, void *unused, void *b, void *c);
void Pane_releaseItemNoop(void *item, void *heap);
void Window_allocItems(Window *self, void *owner, s32 count);
PaneItem *PaneItem_allocArray(void *owner, s32 count);
void Window_releaseItems(void *heap, PaneItem *items, u32 count);
WindowExtents Window_calcFrameExtents(Window *self, u8 count, PaneItem *parts);
}

using ntmv::m2d::PaneClassInfo;

const PaneClassInfo Window::classInfo(&Pane::classInfo);

// Pane_calcRectPair(outA, outB, a, b, c) (0x020b5950, provisional name): outA = a, outB = {b.x - c.y, c.z}
void Pane_calcRectPair(s16 *outA, s16 *outB, const s16 *a, const s16 *b, const s16 *c) {
    outA[0] = a[0];
    outA[1] = a[1];
    outB[0] = b[0] - c[1];
    outB[1] = c[2];
}

// Pane_tailCallCalc(self, unused, b, c) (0x020b5984, provisional name): forwards to Pane_calcScaledBase without the second argument
void Pane_tailCallCalc(void *self, void *unused, void *b, void *c) {
    Pane_calcScaledBase((s16 *)self, (const s16 *)b, (const PaneScaleParam *)c);
}

// Provisional name. Compute the frame's right-hand rectangle.
void Pane_calcRightRect(s16 *outA, s16 *outB, const s16 *origin, const s16 *size, const s16 *inset) {
    int originY;

    originY = origin[1];
    outA[0] = origin[0] + size[0] - inset[1];
    outA[1] = originY;
    outB[0] = inset[1];
    outB[1] = size[1] - inset[3];
}

// Provisional name. Preserve the four-argument callback ABI while scaling both base coordinates.
void Pane_calcScaledBaseWithContext(s16 *out, void *unused, const s16 *scale, const PaneScaleParam *param) {
    u8 flag;
    int index;
    int other;

    flag = param->index;
    index = flag ? 1 : 0;
    other = (index + 1) % 2;
    out[index] = param->base[index] * (scale[index] - 1);
    out[other] = param->base[other] * (scale[other] - 1);
}

// Adjusts two coordinate pairs for the window frame.
void Pane_calcRectOffset(s16 *outA, s16 *outB, const s16 *origin, const s16 *size, const s16 *inset) {
    int shiftedY;

    shiftedY = origin[1] + inset[2];
    outA[0] = origin[0];
    outA[1] = shiftedY;
    outB[0] = inset[0];
    outB[1] = size[1] - inset[2];
}

// Pane_calcScaledY(out, a, scale, param) (0x020b5a70, provisional name): out[index] = base * (scale - 1) for the entry
// index (0 or 1) of param, out[other] = (base + span) * (scale - 1) - (a[1] - 1) * span for the other entry
void Pane_calcScaledY(s16 *out, const s16 *a, const s16 *scale, const PaneScaleParam *param) {
    u8 flag;
    int index;
    int other;
    int sum;

    flag = param->index;
    index = flag ? 1 : 0;
    other = (index + 1) % 2;
    out[index] = param->base[index] * (scale[index] - 1);
    sum = param->base[other] + param->span[other];
    out[other] = sum * (scale[other] - 1) - (a[1] - 1) * param->span[other];
}

// Combines the rectangle coordinates with the window frame inset.
void Pane_calcRectSum(s16 *outA, s16 *outB, const s16 *origin, const s16 *size, const s16 *inset) {
    int adjustedY;
    int adjustedX;

    adjustedY = origin[1] + size[1] - inset[3];
    adjustedX = origin[0] + inset[0];
    outA[0] = adjustedX;
    outA[1] = adjustedY;
    outB[0] = size[0] - inset[0];
    outB[1] = inset[3];
}

// Pane_calcScaledX(out, a, scale, param) (0x020b5b30, provisional name): the x counterpart of Pane_calcScaledY,
// out[index] = (base + span) * (scale - 1) - (a[0] - 1) * span and out[other] = base * (scale - 1)
void Pane_calcScaledX(s16 *out, const s16 *a, const s16 *scale, const PaneScaleParam *param) {
    u8 flag;
    int index;
    int other;
    int sum;

    flag = param->index;
    index = flag ? 1 : 0;
    other = (index + 1) % 2;
    sum = param->base[index] + param->span[index];
    out[index] = sum * (scale[index] - 1) - (a[0] - 1) * param->span[index];
    out[other] = param->base[other] * (scale[other] - 1);
}

// Releases one frame part (0x020b5ba4): nothing to do.
void Pane_releaseItemNoop(void *item, void *heap) {
}

// Constructor (0x020b5ba8): each frame part takes the table entry and the kind of its record
Window *Window_init(Window *self, void *owner, const PaneSpec *spec, const PaneCtx *ctx) {
    s32 i;
    Pane_init(self, spec, ctx);
    *(void **)self = &_ZTVN4ntmv3m2d6WindowE[2];
    self->fillColor = spec->id;
    self->itemCount = 0;
    self->items = NULL;
    if (spec->count != 0) {
        Window_allocItems(self, owner, spec->count);
        for (i = 0; i < self->itemCount; i++) {
            const PaneRecord *record = &spec->records[i];
            self->items[i].source = &ctx->table->base[record->id];
            self->items[i].kind = record->kind;
        }
    }
    return self;
}

// Allocates the array of count frame parts (0x020b5c58).
void Window_allocItems(Window *self, void *owner, s32 count) {
    self->itemCount = 0;
    self->items = PaneItem_allocArray(owner, count);
    self->itemCount = count;
}

// PaneItem_allocArray(owner, count) (0x020b5c84, provisional name): allocates count items (at least one) and clears
// them. Returns NULL when the allocation fails.
PaneItem *PaneItem_allocArray(void *owner, s32 count) {
    PaneItem *array;
    PaneItem *slot;
    u32 i;

    array = (PaneItem *)NNS_FndAllocFromAllocator(*(void **)owner, (count == 0 ? 1 : count) << 3);
    if (array == NULL) {
        return NULL;
    }
    for (i = 0; i < (u32)count; i++) {
        slot = &array[i];
        if (slot != NULL) {
            slot->source = NULL;
            slot->kind = 0;
        }
    }
    return array;
}

// Releases the frame parts and the children (0x020b5cd4).
void Window::release(void *heap) {
    Window_releaseItems(heap, items, itemCount);
    Pane::release(heap);
}

// Window_releaseItems(heap, items, count) (0x020b5d00, provisional name): calls the release callback on every item,
// then frees the array through the allocator of heap
void Window_releaseItems(void *heap, PaneItem *items, u32 count) {
    u32 i;

    if (items == NULL) {
        return;
    }
    for (i = 0; i < count; i++) {
        Pane_releaseItemNoop(&items[i], heap);
    }
    NNS_FndFreeToAllocator(*(void **)heap, items);
}

static inline void Window_drawContent(Window *self, void *buffer, WindowExtents *extents) {
    s16 ofs[2];
    ofs[0] = self->ofsX;
    ofs[1] = self->ofsY;
    self->drawContent(buffer, ofs, &extents->left);
}
static inline void Window_drawSingleFrame(Window *self, void *buffer, WindowExtents *extents) {
    s16 ofs[2];
    ofs[0] = self->ofsX;
    ofs[1] = self->ofsY;
    self->drawSingleFrame(buffer, ofs, self->items, &extents->left);
}
static inline void Window_drawQuadFrame(Window *self, void *buffer, WindowExtents *extents) {
    s16 ofs[2];
    ofs[0] = self->ofsX;
    ofs[1] = self->ofsY;
    self->drawQuadFrame(buffer, ofs, self->items, &extents->left);
}

// Draws the content, then the frame of one or four pictures, each at the offset of the pane (0x020b5d48).
void Window::visit(void *buffer) {
    WindowExtents extents = Window_calcFrameExtents(this, itemCount, items);
    Window_drawContent(this, buffer, &extents);
    switch (itemCount) {
    case 1:
        Window_drawSingleFrame(this, buffer, &extents);
        break;
    case 4:
        Window_drawQuadFrame(this, buffer, &extents);
        break;
    }
}

static inline void setPair(s16 *v, s16 first, s16 second) {
    v[0] = first;
    v[1] = second;
}

// Fills the pane rectangle inside the frame with the colour of the window (0x020b5e48).
void Window::drawContent(void *buffer, const s16 *ofs, const s16 *extents) {
    u16 tile = fillColor;
    s16 pos[2];
    s16 size[2];

    if ((tile & 0x8000) == 0) {
        return;
    }
    setPair(size, sizeX - extents[0] - extents[1], sizeY - extents[2] - extents[3]);
    setPair(pos, ofs[0] + extents[0], ofs[1] + extents[2]);
    TileBuffer_fillRect(buffer, pos, size, tile);
}

// Reads the size of the picture of one window part
static inline void Window_readTileSize(s16 *tile, const PaneItem *item) {
    const u16 *data = *(const u16 **)item->source;
    s16 w = data[0];
    s16 h = data[1];
    tile[0] = w;
    tile[1] = h;
}

// Draws the four sides of a frame built from the one picture of the window: each part is computed from the pane
// rectangle and the extents, its texture base is taken from the scale record of that side (0x020b5ec4)
void Window::drawSingleFrame(void *buffer, const s16 *ofs, const PaneItem *parts, const s16 *extents) {
    s16 tile[2];
    s16 scaled[2];
    s16 pos[2];
    s16 size[2];

    const u16 *data = *(const u16 **)parts[0].source;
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
        selfSize[0] = sizeX;
        selfSize[1] = sizeY;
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
        TileBuffer_blitMapRect(buffer, partPos, partSize, &parts[0].source, partBase, scale);
    }
    Pane_calcRightRect(pos, size, ofs, &sizeX, extents);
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
        TileBuffer_blitMapRect(buffer, partPos, partSize, &parts[0].source, partBase, scale);
    }
    Pane_calcRectSum(pos, size, ofs, &sizeX, extents);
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
        TileBuffer_blitMapRect(buffer, partPos, partSize, &parts[0].source, partBase, scale);
    }
    Pane_calcRectOffset(pos, size, ofs, &sizeX, extents);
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
        TileBuffer_blitMapRect(buffer, partPos, partSize, &parts[0].source, partBase, scale);
    }
}

// Draws the four parts of a frame, each from its own picture and scale record (item kind) (0x020b6158)
void Window::drawQuadFrame(void *buffer, const s16 *ofs, const PaneItem *parts, const s16 *extents) {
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
        selfSize[0] = sizeX;
        selfSize[1] = sizeY;
        origin[0] = ofs[0];
        origin[1] = ofs[1];
        Pane_calcRectPair(pos, size, origin, selfSize, extents);
    }
    {
        s16 tile[2];
        Point partPos;
        Point partSize;
        Point partBase;
        PaneScaleParam *scale = PaneScale_get(parts[0].kind);
        Window_readTileSize(tile, &parts[0]);
        Pane_tailCallCalc(scaled, size, tile, scale);
        partBase.x = scaled[0];
        partBase.y = scaled[1];
        partSize.x = size[0];
        partSize.y = size[1];
        partPos.x = pos[0];
        partPos.y = pos[1];
        TileBuffer_blitMapRect(buffer, partPos, partSize, &parts[0].source, partBase, scale);
    }
    Pane_calcRightRect(pos, size, ofs, &sizeX, extents);
    {
        s16 tile[2];
        Point partPos;
        Point partSize;
        Point partBase;
        PaneScaleParam *scale = PaneScale_get(parts[1].kind);
        Window_readTileSize(tile, &parts[1]);
        Pane_calcScaledBaseWithContext(scaled, size, tile, scale);
        partBase.x = scaled[0];
        partBase.y = scaled[1];
        partSize.x = size[0];
        partSize.y = size[1];
        partPos.x = pos[0];
        partPos.y = pos[1];
        TileBuffer_blitMapRect(buffer, partPos, partSize, &parts[1].source, partBase, scale);
    }
    Pane_calcRectSum(pos, size, ofs, &sizeX, extents);
    {
        s16 tile[2];
        Point partPos;
        Point partSize;
        Point partBase;
        PaneScaleParam *scale = PaneScale_get(parts[3].kind);
        Window_readTileSize(tile, &parts[3]);
        Pane_calcScaledX(scaled, size, tile, scale);
        partBase.x = scaled[0];
        partBase.y = scaled[1];
        partSize.x = size[0];
        partSize.y = size[1];
        partPos.x = pos[0];
        partPos.y = pos[1];
        TileBuffer_blitMapRect(buffer, partPos, partSize, &parts[3].source, partBase, scale);
    }
    Pane_calcRectOffset(pos, size, ofs, &sizeX, extents);
    {
        s16 tile[2];
        Point partPos;
        Point partSize;
        Point partBase;
        PaneScaleParam *scale = PaneScale_get(parts[2].kind);
        Window_readTileSize(tile, &parts[2]);
        Pane_calcScaledY(scaled, size, tile, scale);
        partBase.x = scaled[0];
        partBase.y = scaled[1];
        partSize.x = size[0];
        partSize.y = size[1];
        partPos.x = pos[0];
        partPos.y = pos[1];
        TileBuffer_blitMapRect(buffer, partPos, partSize, &parts[2].source, partBase, scale);
    }
}

// Width of the window frame on each side, from the sizes of its frame textures: one texture serves all sides, four give
// one side each.
WindowExtents Window_calcFrameExtents(Window *self, u8 count, PaneItem *parts) {
    WindowExtents result = {0, 0, 0, 0};
    switch (count) {
    case 1: {
        u16 *size = *(u16 **)parts[0].source;
        s16 y = size[1];
        s16 x = size[0];
        result.top = y;
        result.left = x;
        result.right = x;
        result.bottom = y;
        break;
    }
    case 4:
        result.top = (*(u16 **)parts[0].source)[1];
        result.right = (*(u16 **)parts[1].source)[0];
        result.bottom = (*(u16 **)parts[3].source)[1];
        result.left = (*(u16 **)parts[2].source)[0];
        break;
    }
    return result;
}

// (0x020b64f0)
const PaneClassInfo *Window::getClassInfo() const {
    return &classInfo;
}
