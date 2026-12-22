#include "engine/functions.h"
#include "ui/widget/pane.h"

namespace {
class PaneVisitor {
public:
    virtual void *classInfo(void);
    virtual void release(void *arg);
    virtual void setOffset(void *ctx, void *delta);
    virtual void visit(void *arg);
};
}

// Pane_setOffsetTree(obj, arg, pos) (0x020b5744, provisional name): sets the offset of a pane, then of its children
// relative to the offset it computed.
void Pane_setOffsetTree(void *obj, void *arg, s16 *pos) {
    Pane *self = (Pane *)obj;
    s16 delta[2];
    s16 childPos[2];
    s32 i;

    delta[0] = pos[0];
    delta[1] = pos[1];
    ((PaneVisitor *)obj)->setOffset(arg, delta);
    for (i = 0; i < self->childCount; i++) {
        childPos[0] = self->ofsX;
        childPos[1] = self->ofsY;
        Pane_setOffsetTree(self->children[i], arg, childPos);
    }
}
