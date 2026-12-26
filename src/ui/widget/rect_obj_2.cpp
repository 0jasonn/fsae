#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "ui/widget/rect_obj.h"
#include "ui/widget/ui_element.h"

// rect_obj: functions UIElement_init (0x020b7c50), UIElement_release (0x020b7cd0) and UIElement_update (0x020b7cd4).
// UIElement_initWithRect (0x020b7c80) is in rect_obj.cpp. uiElementVtable is the vtable of UIElement. While the hidden bit of the
// flags is set, UIElement_update does nothing.


// UIElement_release(self) (0x020b7cd0, provisional name): does nothing
extern "C" void UIElement_release(UIElement *self);
void UIElement_release(UIElement *self) {
}

// UIElement_update(self, pos) (0x020b7cd4, provisional name): unless the flag bit 0 is set, the bounds are the position
// plus the offset
extern "C" void UIElement_update(UIElement *self, void *unused, const s16 *pos);
void UIElement_update(UIElement *self, void *unused, const s16 *pos) {
    if (self->bits.hidden) {
        return;
    }
    self->screenY = pos[1] + self->offsetY;
    self->screenX = pos[0] + self->offsetX;
}
