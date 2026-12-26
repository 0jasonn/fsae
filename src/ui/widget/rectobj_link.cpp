#include "engine/functions.h"
#include "ui/widget/rectobj_link.h"
#include "ui/widget/ui_element.h"

// UIStatic_seek (0x020b7fec): forwards the call to ResPlayerPool_seek with the value stored at +0x14 of the object.

void UIStatic_seek(void *selfv, void *ctx, s32 arg) {
    UIStatic *self = (UIStatic *)selfv;

    ResPlayerPool_seek((u8 *)ctx, self->cellSlot, arg);
}
