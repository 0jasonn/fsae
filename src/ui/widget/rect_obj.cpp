#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "ui/widget/rect_obj.h"
#include "ui/widget/ui_element.h"

// UIElement constructors at 0x020b7c50 and 0x020b7c80. Bit 0 of the flag byte freezes the bounds.


// UIElement_init(self) (0x020b7c50, provisional name): sets the vtable and clears the record
extern "C" void UIElement_init(UIElement *self);
void UIElement_init(UIElement *self) {
    *(void **)self = uiElementVtable;
    self->offsetX = 0;
    self->offsetY = 0;
    self->sizeX = 0;
    self->sizeY = 0;
    self->screenX = 0;
    self->screenY = 0;
    self->flags = 0;
}

// Clears the rectangle before reading the supplied position and size, in the original access order.
UIElement *UIElement_initWithRect(UIElement *self, const s16 *pos, const s16 *size) {
    volatile UIElement *target;
    volatile const s16 *position;
    volatile const s16 *dimensions;

    target = self;
    position = pos;
    dimensions = size;
    *(void *volatile *)target = uiElementVtable;
    target->offsetX = 0;
    target->offsetY = 0;
    target->sizeX = 0;
    target->sizeY = 0;
    target->screenX = 0;
    target->screenY = 0;
    target->flags = 0;
    target->offsetX = position[0];
    target->offsetY = position[1];
    target->sizeX = dimensions[0];
    target->sizeY = dimensions[1];
    return self;
}
