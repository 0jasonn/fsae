#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/table_set_api.h"
#include "ui/widget/rectobj_link.h"
#include "ui/widget/ui_element.h"

// ObjButton of the manual viewer's widget library (ui/widget/ui_element.h).

ObjButton::ObjButton() : cellSlot(-1), pressTimer(0) {}

// ObjButton_setup(self, pos, size, value) (0x020b82cc, provisional name): the same code as
// UIStatic_setup
void ObjButton_setup(void *selfv, s16 *pos, s16 *size, s32 value) {
    ObjButton *self = (ObjButton *)selfv;
    self->offsetX = pos[0];
    self->offsetY = pos[1];
    self->sizeX = size[0];
    self->sizeY = size[1];
    self->cellSlot = value;
}

// Draws the button when it is on screen: frame 0 normal, 1 pressed or with the press timer running, 2 disabled.
void ObjButton::update(void *owner, CtrlPos16 *parentPos) {
    s16 checkPos[2];
    s32 kind;

    checkPos[0] = parentPos->x;
    checkPos[1] = parentPos->y;
    if (UIElement_updateIsOnScreen(this, checkPos) == FALSE) {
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
    ResPlayerPool_draw(*(ResPlayerPool **)owner, cellSlot, screenX * 0x1000, screenY * 0x1000);
}

// ObjButton_countDown(self) (0x020b8384, provisional name): decrements the count when it is not zero
void ObjButton_countDown(void *selfv) {
    ObjButton *self = (ObjButton *)selfv;
    if (self->pressTimer != 0) {
        self->pressTimer = self->pressTimer - 1;
    }
}
