#include "engine/functions.h"
#include "engine/bitstream.h"
#include "ui/widget/rectobj_link.h"
#include "ui/widget/ui_element.h"
#include "ui/widget/rect_obj.h"

// ManualButton_update (0x020bba88): if the object is inside its bounds (UIElement_updateIsOnScreen), works out the
// kind of the object from its flags, then writes its position into the owner's table: the item at +0x24 when set,
// and the value at +0x14 or +0x20 (selected by +0x28).
extern "C" void ManualButton_update(void *selfv, void *ctx, s16 *pos);
void ManualButton_update(void *selfv, void *ctx, s16 *pos) {
    ManualButton *self = (ManualButton *)selfv;
    s16 localPos[2];
    s32 kind;
    s32 value;

    localPos[0] = pos[0];
    localPos[1] = pos[1];
    if (!UIElement_updateIsOnScreen(self, localPos)) {
        return;
    }
    kind = 0;
    if (self->pressTimer != 0) {
        kind = 1;
    } else if (!self->bits.disabled) {
        if (self->bits.pressed) {
            kind = 1;
        } else if (self->selected != 0) {
            kind = 3;
        }
    } else {
        kind = 2;
    }
    if (self->useAltCell != 0) {
        value = self->altCellSlot;
    } else {
        value = self->cellSlot;
    }
    if (self->numberCellSlot != -1) {
        ResPlayerPool_seek(*(u8 **)ctx, self->numberCellSlot, kind);
        ResPlayerPool_draw(*(struct ResPlayerPool **)ctx, self->numberCellSlot, self->screenX << 12, self->screenY << 12);
    }
    ResPlayerPool_seek(*(u8 **)ctx, value, kind);
    ResPlayerPool_draw(*(struct ResPlayerPool **)ctx, value, self->screenX << 12, self->screenY << 12);
}
