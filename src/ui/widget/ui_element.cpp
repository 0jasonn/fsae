#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/table_set_api.h"
#include "ui/widget/tilebuf.h"
#include "ui/widget/ui_element.h"

// UIElement, the base class of the manual viewer's widget library (ui/widget/ui_element.h). The bit hidden freezes the
// bounds.

UIElement::UIElement()
    : offset(0, 0), size(0, 0), screenPos(0, 0), flags(0) {}

UIElement::UIElement(Point pos, Point size)
    : offset(0, 0), size(0, 0), screenPos(0, 0), flags(0) {
    this->offset = pos;
    this->size = size;
}

// Nothing to release (0x020b7cd0).
void UIElement::release(void *holder) {
}

// Unless the element is hidden, its bounds are the position of the parent plus the offset (0x020b7cd4).
void UIElement::update(void *owner, Point parentPos) {
    if (bits.hidden) {
        return;
    }
    place(parentPos);
}

extern "C" Point UIElement_calcTopLeft(UIElement *self);
extern "C" BOOL UIElement_isOnScreen(UIElement *self);

// UIElement_isOnScreen(self) (0x020b7d08, provisional name): the top left corner is left of 0x100 and above 0xc0, and the
// rectangle extends past the top left corner (its far corner is positive)
BOOL UIElement_isOnScreen(UIElement *self) {
    BOOL inX;
    BOOL inside;
    s32 x;
    BOOL result;
    Point topLeft = UIElement_calcTopLeft(self);

    x = topLeft.x;
    result = 0;
    inside = 0;
    inX = 0;
    if (x < 0x100 && topLeft.y < 0xc0) {
        inside = 1;
    }
    if (inside != 0) {
        if (x + self->size.x > 0) {
            inX = 1;
        }
    }
    if (inX != 0) {
        if (topLeft.y + self->size.y > 0) {
            result = 1;
        }
    }
    return result;
}

// UIElement_updateIsOnScreen(self, parentPos) (0x020b7d74, provisional name): does what UIElement::update does, then returns whether the
// rectangle is on the screen (nothing is done and FALSE returned while the bounds are frozen)
BOOL UIElement_updateIsOnScreen(UIElement *self, Point parentPos) {
    if (self->bits.hidden) {
        return FALSE;
    }
    self->place(parentPos);
    return UIElement_isOnScreen(self);
}

// UIElement_hitTest(self, pos) (0x020b7db4, provisional name): whether the position is inside the object's rectangle. A
// frozen object is never hit.
BOOL UIElement_hitTest(void *obj, Point pos) {
    UIElement *self = (UIElement *)obj;

    if (self->bits.hidden) {
        return FALSE;
    }
    s32 width = self->size.x;
    s32 height = self->size.y;
    Point topLeft = UIElement_calcTopLeft(self);
    Rect rect(topLeft.x, topLeft.y, width, height);
    return rect.contains(pos);
}

// (0x020b7e48)
void UIElement::setOffset(Point newOffset) {
    offset = newOffset;
}

// (0x020b7e5c)
void UIElement::setSize(Point newSize) {
    size = newSize;
}

// Shows or hides the element (0x020b7e70).
void UIElement::setEnabled(s32 enabled) {
    bits.hidden = (enabled == 0);
}

// UIElement_updatePressed(self, pos) (0x020b7e94, provisional name): when the bounds are not frozen and bit 1 is clear,
// the hit flag (bit 2) becomes the result of UIElement_hitTest for pos
void UIElement_updatePressed(void *selfv, Point pos) {
    UIElement *self = (UIElement *)selfv;

    if (self->bits.hidden) {
        return;
    }
    if (self->bits.disabled) {
        return;
    }
    self->flags = (self->flags & ~4) | ((UIElement_hitTest(self, pos) & 1) << 2);
}

// The top left corner on the screen: the centre minus half the size (0x020b7ef8, provisional name).
Point UIElement_calcTopLeft(UIElement *self) {
    return Point(self->screenPos.x - self->size.x / 2, self->screenPos.y - self->size.y / 2);
}
