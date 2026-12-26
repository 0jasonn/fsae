#include "types.h"
#include "ui/widget/rect_list.h"
#include "ui/widget/ui_element.h"

struct ResPlayerPool;

extern "C" BOOL UIElement_updateIsOnScreen(UIElement *self, const s16 *pos);
extern "C" s32 ResPlayerPool_seek(u8 *owner, s32 index, s32 kind);
extern "C" BOOL ResPlayerPool_draw(ResPlayerPool *owner, s32 index, s32 x, s32 y);

// Provisional parameter types follow the shared rect-list layout. Bounds are passed as 20.12 coordinates.
extern "C" void ObjButton_update(ObjButton *self, void **owner, s16 *pos);
void ObjButton_update(ObjButton *self, void **owner, s16 *pos) {
    s16 checkPos[2];
    s32 kind;

    checkPos[0] = pos[0];
    checkPos[1] = pos[1];
    if (UIElement_updateIsOnScreen(self, checkPos) == FALSE) {
        return;
    }
    kind = 0;
    if (self->pressTimer != 0) {
        kind = 1;
    } else {
        UIElementFlags *flags = &self->bits;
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
    ResPlayerPool_seek((u8 *)*owner, self->cellSlot, kind);
    ResPlayerPool_draw((ResPlayerPool *)*owner, self->cellSlot, self->screenX * 0x1000, self->screenY * 0x1000);
}
