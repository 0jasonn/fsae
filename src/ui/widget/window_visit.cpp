#include "engine/functions.h"
#include "ui/widget/tilebuf.h"
#include "ui/widget/pane.h"
#include "ui/widget/rectangle_query.h"

namespace {
// The vtable slots of Window: 4 draws the content, 5 and 6 draw a frame of one or four parts
class WindowVisitor {
public:
    virtual void *classInfo(void);
    virtual void release(void *arg);
    virtual void setOffset(void *ctx, void *delta);
    virtual void visit(void *arg);
    virtual void drawContent(void *arg, s16 *ofs, WindowExtents *extents);
    virtual void drawSingleFrame(void *arg, s16 *ofs, void *items, WindowExtents *extents);
    virtual void drawQuadFrame(void *arg, s16 *ofs, void *items, WindowExtents *extents);
};
}

static inline void Window_drawContent(Pane *self, void *arg, WindowExtents *extents) {
    s16 ofs[2];
    ofs[0] = self->ofsX;
    ofs[1] = self->ofsY;
    ((WindowVisitor *)self)->drawContent(arg, ofs, extents);
}
static inline void Window_visitSingleFrame(Pane *self, void *arg, WindowExtents *extents) {
    s16 ofs[2];
    ofs[0] = self->ofsX;
    ofs[1] = self->ofsY;
    ((WindowVisitor *)self)->drawSingleFrame(arg, ofs, self->items, extents);
}
static inline void Window_visitQuadFrame(Pane *self, void *arg, WindowExtents *extents) {
    s16 ofs[2];
    ofs[0] = self->ofsX;
    ofs[1] = self->ofsY;
    ((WindowVisitor *)self)->drawQuadFrame(arg, ofs, self->items, extents);
}
// Window_visit(self, buffer) (provisional): visit of Window. Draws the content, then the frame selected by the item count,
// each at the offset of the pane
extern "C" void Window_visit(Pane *self, void *arg) {
    WindowExtents extents = Window_calcFrameExtents(self, self->itemCount, (PaneItem *)self->items);
    Window_drawContent(self, arg, &extents);
    switch (self->itemCount) {
    case 1:
        Window_visitSingleFrame(self, arg, &extents);
        break;
    case 4:
        Window_visitQuadFrame(self, arg, &extents);
        break;
    }
}

static inline void setPair(s16 *v, s16 first, s16 second) {
    v[0] = first;
    v[1] = second;
}

// Window_fillContent(self, buffer, ofs, extents) (0x020b5e48, provisional name): slot 4 of the Window vtable
// (drawContent). Fills the pane rectangle inside the frame extents with the tile of the window
extern "C" void Window_fillContent(Pane *self, void *buffer, const s16 *ofs, const s16 *extents) {
    u16 tile = self->fillColor;
    s16 pos[2];
    s16 size[2];

    if ((tile & 0x8000) == 0) {
        return;
    }
    setPair(size, self->sizeX - extents[0] - extents[1], self->sizeY - extents[2] - extents[3]);
    setPair(pos, ofs[0] + extents[0], ofs[1] + extents[2]);
    TileBuffer_fillRect(buffer, pos, size, tile);
}
