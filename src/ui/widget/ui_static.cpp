#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/table_set_api.h"
#include "ui/widget/rectobj_link.h"
#include "ui/widget/ui_element.h"

// UIStatic of the manual viewer's widget library (ui/widget/ui_element.h): an element drawn with one cell animation.

UIStatic::UIStatic() : cellSlot(-1) {}

// UIStatic_setup(self, pos, size, value) (0x020b7f78, provisional name): offset from pos, size from size and
// the field at +0x14 from value
void UIStatic_setup(void *selfv, s16 *pos, s16 *size, s32 value) {
    UIStatic *self = (UIStatic *)selfv;
    self->offsetX = pos[0];
    self->offsetY = pos[1];
    self->sizeX = size[0];
    self->sizeY = size[1];
    self->cellSlot = value;
}

// Draws the cell animation when the element is on the screen (0x020b7fa0). The first word of owner is the ResPlayerPool.
void UIStatic::update(void *owner, CtrlPos16 *parentPos) {
    s16 point[2];

    point[0] = parentPos->x;
    point[1] = parentPos->y;
    if (UIElement_updateIsOnScreen(this, point) == FALSE) {
        return;
    }
    ResPlayerPool_draw(*(ResPlayerPool **)owner, cellSlot, screenX << 12, screenY << 12);
}

// Selects frame arg of the element's cell animation.
void UIStatic_seek(void *selfv, void *ctx, s32 arg) {
    UIStatic *self = (UIStatic *)selfv;

    ResPlayerPool_seek((u8 *)ctx, self->cellSlot, arg);
}

// UIStatic_advance(self, arg) (0x020b8004, provisional name): ResPlayerPool_advance((u8 *)arg, field at +0x14, 0x1000)
void UIStatic_advance(UIStatic *self, void *arg) {
    ResPlayerPool_advance((u8 *)arg, self->cellSlot, 0x1000);
}
