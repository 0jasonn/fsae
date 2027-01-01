#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/table_set_api.h"
#include "ui/widget/rectobj_link.h"
#include "ui/widget/ui_element.h"

// ObjButton of the manual viewer's widget library (ui/widget/ui_element.h).

ObjButton::ObjButton() : cellSlot(-1), pressTimer(0) {}

// Places the button and gives it its cell animation (0x020b82cc, provisional name).
void ObjButton_setup(void *selfv, Point pos, Point size, s32 cellSlot) {
    ObjButton *self = (ObjButton *)selfv;
    self->offset = pos;
    self->size = size;
    self->cellSlot = cellSlot;
}

// Draws the button when it is on screen: frame 0 normal, 1 pressed or with the press timer running, 2 disabled.
void ObjButton::update(void *owner, Point parentPos) {
    s32 kind;

    if (UIElement_updateIsOnScreen(this, parentPos) == FALSE) {
        return;
    }
    kind = 0;
    if (pressTimer != 0) {
        kind = 1;
    } else {
        UIElementFlags *flags = &bits;
        if (flags->disabled) {
            goto kindTwo;
        }
        if (flags->pressed) {
            kind = 1;
        }
        goto setupCalls;
    kindTwo:
        kind = 2;
    }
setupCalls:
    ResPlayerPool_seek(*(u8 **)owner, cellSlot, kind);
    ResPlayerPool_draw(*(ResPlayerPool **)owner, cellSlot, screenPos.x * 0x1000, screenPos.y * 0x1000);
}

// ObjButton_countDown(self) (0x020b8384, provisional name): decrements the count when it is not zero
void ObjButton_countDown(void *selfv) {
    ObjButton *self = (ObjButton *)selfv;
    if (self->pressTimer != 0) {
        self->pressTimer = self->pressTimer - 1;
    }
}
