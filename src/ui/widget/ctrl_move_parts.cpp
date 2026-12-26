#include "ui/widget/ctrl_select.h"
#include "ui/widget/tilebuf.h"

void ManualTocPanel_update(ManualTocPanel *self, s32 arg, const s16 *pos) {
    if (self->bits.hidden) return;
    s16 px = pos[0];
    s16 ox = self->offsetX;
    s16 py = pos[1];
    s16 oy = self->offsetY;
    self->screenX = px + ox;
    self->screenY = py + oy;
    Point p1;
    p1.x = self->screenX;
    p1.y = self->screenY;
    ((UIElement *)&self->openPanel)->update((void *)arg, (const CtrlPos16 *)&p1);
    Point p2;
    p2.x = self->screenX;
    p2.y = self->screenY;
    ((UIElement *)&self->closedPanel)->update((void *)arg, (const CtrlPos16 *)&p2);
    s16 y = self->openPanel.screenY - self->screenY;
    self->bgOffset[0].y = y;
    self->bgOffset[2].y = y;
    s16 sy = self->chapters->screenY - self->screenY;
    s16 sx = self->chapters->screenX - self->screenX;
    if (self->mode == 2) {
        self->bgOffset[1].x = 0x40;
        self->bgOffset[1].y = sy + 0x24;
    } else {
        self->bgOffset[1].x = sx;
        self->bgOffset[1].y = sy + 0x24;
    }
}
