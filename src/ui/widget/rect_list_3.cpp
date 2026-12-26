#include "engine/functions.h"
#include "ui/widget/uiobj_create.h"
#include "engine/heap_vcall.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_list.h"

// rect_list_3: function ObjButton_countDown (0x020b8384), matching.

extern "C" void UIElement_release(void *self, void *arg);
extern "C" BOOL UIElement_updateIsOnScreen(void *self, s16 *pos);
extern "C" void ResPlayerPool_seek(void *owner, void *value, s32 kind);
extern "C" void ResPlayerPool_draw(void *owner, void *value, s32 x, s32 y);

// ObjButton_countDown(self) (0x020b8384, provisional name): decrements the count when it is not zero
extern "C" void ObjButton_countDown(ObjButton *self);
void ObjButton_countDown(ObjButton *self) {
    if (self->pressTimer != 0) {
        self->pressTimer = self->pressTimer - 1;
    }
}
