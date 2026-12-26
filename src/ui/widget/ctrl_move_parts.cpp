#include "ui/widget/ctrl_select.h"
#include "ui/widget/tilebuf.h"

// These two embedded parts have their move callback in the second vtable slot.
class CtrlMovePart {
public:
    virtual void release(s32 arg);
    virtual void move(s32 arg, Point *pos);
};

void Ctrl_update(CtrlSelectObj *self, s32 arg, const s16 *pos) {
    if (self->flags10.disabled) return;
    s16 px = pos[0];
    s16 ox = self->baseX;
    s16 py = pos[1];
    s16 oy = self->baseY;
    self->posX = px + ox;
    self->posY = py + oy;
    Point p1;
    p1.x = self->posX;
    p1.y = self->posY;
    ((CtrlMovePart *)self->subA)->move(arg, &p1);
    Point p2;
    p2.x = self->posX;
    p2.y = self->posY;
    ((CtrlMovePart *)self->subB)->move(arg, &p2);
    s16 y = self->openPanelBoundY - self->posY;
    self->bg0Y = y;
    self->bg2Y = y;
    s16 sy = self->sliderA->posY - self->posY;
    s16 sx = self->sliderA->posX - self->posX;
    if (self->mode == 2) {
        self->bg1X = 0x40;
        self->bg1Y = sy + 0x24;
    } else {
        self->bg1X = sx;
        self->bg1Y = sy + 0x24;
    }
}
