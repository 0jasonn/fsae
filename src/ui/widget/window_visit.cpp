#include "engine/functions.h"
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
    WindowExtents extents = func_020b6430(self, self->itemCount, (PaneItem *)self->items);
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
