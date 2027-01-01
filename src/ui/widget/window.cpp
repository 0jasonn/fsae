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
void Pane_calcRectPair(Point *outA, Point *outB, const Point origin, const Point size, const s16 *inset);
void Pane_tailCallCalc(Point *base, const Point &partSize, const Point &picture, const PaneScaleParam *param);
void Pane_releaseItemNoop(void *item, void *heap);
void Window_allocItems(Window *self, void *owner, s32 count);
PaneItem *PaneItem_allocArray(void *owner, s32 count);
void Window_releaseItems(void *heap, PaneItem *items, u32 count);
WindowExtents Window_calcFrameExtents(Window *self, u8 count, PaneItem *parts);
}

using ntmv::m2d::PaneClassInfo;

const PaneClassInfo Window::classInfo(&Pane::classInfo);

// Pane_calcRectPair(outA, outB, origin, size, inset) (0x020b5950, provisional name): position and size of the top part
void Pane_calcRectPair(Point *outA, Point *outB, const Point origin, const Point size, const s16 *inset) {
    outA->x = origin.x;
    outA->y = origin.y;
    outB->x = size.x - inset[1];
    outB->y = inset[2];
}

// Pane_tailCallCalc(base, partSize, picture, param) (0x020b5984, provisional name): forwards to Pane_calcScaledBase without the size of the part
void Pane_tailCallCalc(Point *base, const Point &partSize, const Point &picture, const PaneScaleParam *param) {
    Pane_calcScaledBase(base, picture, param);
}

// Provisional name. Compute the frame's right-hand rectangle.
void Pane_calcRightRect(Point *outA, Point *outB, const Point &origin, const Point &size, const s16 *inset) {
    int originY;

    originY = origin.y;
    outA->x = origin.x + size.x - inset[1];
    outA->y = originY;
    outB->x = inset[1];
    outB->y = size.y - inset[3];
}

// Provisional name. Preserve the four-argument callback ABI while scaling both base coordinates.
void Pane_calcScaledBaseWithContext(Point *base, const Point &partSize, const Point &picture, const PaneScaleParam *param) {
    u8 flag;
    int index;
    int other;

    flag = param->index;
    index = flag ? 1 : 0;
    other = (index + 1) % 2;
    (*base)[index] = param->base[index] * (picture[index] - 1);
    (*base)[other] = param->base[other] * (picture[other] - 1);
}

// Adjusts two coordinate pairs for the window frame.
void Pane_calcRectOffset(Point *outA, Point *outB, const Point &origin, const Point &size, const s16 *inset) {
    int shiftedY;

    shiftedY = origin.y + inset[2];
    outA->x = origin.x;
    outA->y = shiftedY;
    outB->x = inset[0];
    outB->y = size.y - inset[2];
}

// Pane_calcScaledY(base, partSize, picture, param) (0x020b5a70, provisional name): (*base)[index] = base * (picture - 1) for the entry
// index (0 or 1) of param, (*base)[other] = (base + span) * (picture - 1) - (partSize.y - 1) * span for the other entry
void Pane_calcScaledY(Point *base, const Point &partSize, const Point &picture, const PaneScaleParam *param) {
    u8 flag;
    int index;
    int other;
    int sum;

    flag = param->index;
    index = flag ? 1 : 0;
    other = (index + 1) % 2;
    (*base)[index] = param->base[index] * (picture[index] - 1);
    sum = param->base[other] + param->span[other];
    (*base)[other] = sum * (picture[other] - 1) - (partSize.y - 1) * param->span[other];
}

// Combines the rectangle coordinates with the window frame inset.
void Pane_calcRectSum(Point *outA, Point *outB, const Point &origin, const Point &size, const s16 *inset) {
    int adjustedY;
    int adjustedX;

    adjustedY = origin.y + size.y - inset[3];
    adjustedX = origin.x + inset[0];
    outA->x = adjustedX;
    outA->y = adjustedY;
    outB->x = size.x - inset[0];
    outB->y = inset[3];
}

// Pane_calcScaledX(base, partSize, picture, param) (0x020b5b30, provisional name): the x counterpart of Pane_calcScaledY,
// (*base)[index] = (base + span) * (picture - 1) - (partSize.x - 1) * span and (*base)[other] = base * (picture - 1)
void Pane_calcScaledX(Point *base, const Point &partSize, const Point &picture, const PaneScaleParam *param) {
    u8 flag;
    int index;
    int other;
    int sum;

    flag = param->index;
    index = flag ? 1 : 0;
    other = (index + 1) % 2;
    sum = param->base[index] + param->span[index];
    (*base)[index] = sum * (picture[index] - 1) - (partSize.x - 1) * param->span[index];
    (*base)[other] = param->base[other] * (picture[other] - 1);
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


// Draws the content, then the frame of one or four pictures, each at the offset of the pane (0x020b5d48).
void Window::visit(void *buffer) {
    WindowExtents extents = Window_calcFrameExtents(this, itemCount, items);
    drawContent(buffer, pagePos, &extents.left);
    switch (itemCount) {
    case 1:
        drawSingleFrame(buffer, pagePos, items, &extents.left);
        break;
    case 4:
        drawQuadFrame(buffer, pagePos, items, &extents.left);
        break;
    }
}

// Fills the pane rectangle inside the frame with the colour of the window (0x020b5e48).
void Window::drawContent(void *buffer, const Point ofs, const s16 *extents) {
    u16 tile = fillColor;

    if ((tile & 0x8000) == 0) {
        return;
    }
    TileBuffer_fillRect(buffer, Point(ofs.x + extents[0], ofs.y + extents[2]),
                        Point(size.x - extents[0] - extents[1], size.y - extents[2] - extents[3]), tile);
}

// Draws the four sides of a frame built from the one picture of the window: each part is computed from the pane
// rectangle and the extents, its texture base is taken from the scale record of that side (0x020b5ec4)
void Window::drawSingleFrame(void *buffer, const Point ofs, const PaneItem *parts, const s16 *extents) {
    Point picture = Picture_getSize(parts[0].source);
    Point base(0, 0);
    Point partPos(0, 0);
    Point partSize(0, 0);

    Pane_calcRectPair(&partPos, &partSize, ofs, size, extents);
    {
        PaneScaleParam *scale = PaneScale_get(0);
        Pane_tailCallCalc(&base, partSize, picture, scale);
        TileBuffer_blitMapRect(buffer, partPos, partSize, &parts[0].source, base, scale);
    }
    Pane_calcRightRect(&partPos, &partSize, ofs, size, extents);
    {
        PaneScaleParam *scale = PaneScale_get(1);
        Pane_calcScaledBaseWithContext(&base, partSize, picture, scale);
        TileBuffer_blitMapRect(buffer, partPos, partSize, &parts[0].source, base, scale);
    }
    Pane_calcRectSum(&partPos, &partSize, ofs, size, extents);
    {
        PaneScaleParam *scale = PaneScale_get(4);
        Pane_calcScaledX(&base, partSize, picture, scale);
        TileBuffer_blitMapRect(buffer, partPos, partSize, &parts[0].source, base, scale);
    }
    Pane_calcRectOffset(&partPos, &partSize, ofs, size, extents);
    {
        PaneScaleParam *scale = PaneScale_get(2);
        Pane_calcScaledY(&base, partSize, picture, scale);
        TileBuffer_blitMapRect(buffer, partPos, partSize, &parts[0].source, base, scale);
    }
}

// Draws the four parts of a frame, each from its own picture and scale record (item kind) (0x020b6158)
void Window::drawQuadFrame(void *buffer, const Point ofs, const PaneItem *parts, const s16 *extents) {
    Point base(0, 0);
    Point partPos(0, 0);
    Point partSize(0, 0);

    Pane_calcRectPair(&partPos, &partSize, ofs, size, extents);
    {
        PaneScaleParam *scale = PaneScale_get(parts[0].kind);
        Pane_tailCallCalc(&base, partSize, Picture_getSize(parts[0].source), scale);
        TileBuffer_blitMapRect(buffer, partPos, partSize, &parts[0].source, base, scale);
    }
    Pane_calcRightRect(&partPos, &partSize, ofs, size, extents);
    {
        PaneScaleParam *scale = PaneScale_get(parts[1].kind);
        Pane_calcScaledBaseWithContext(&base, partSize, Picture_getSize(parts[1].source), scale);
        TileBuffer_blitMapRect(buffer, partPos, partSize, &parts[1].source, base, scale);
    }
    Pane_calcRectSum(&partPos, &partSize, ofs, size, extents);
    {
        PaneScaleParam *scale = PaneScale_get(parts[3].kind);
        Pane_calcScaledX(&base, partSize, Picture_getSize(parts[3].source), scale);
        TileBuffer_blitMapRect(buffer, partPos, partSize, &parts[3].source, base, scale);
    }
    Pane_calcRectOffset(&partPos, &partSize, ofs, size, extents);
    {
        PaneScaleParam *scale = PaneScale_get(parts[2].kind);
        Pane_calcScaledY(&base, partSize, Picture_getSize(parts[2].source), scale);
        TileBuffer_blitMapRect(buffer, partPos, partSize, &parts[2].source, base, scale);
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
