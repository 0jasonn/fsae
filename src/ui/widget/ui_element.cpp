#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/table_set_api.h"
#include "ui/widget/tilebuf.h"
#include "ui/widget/ui_element.h"

// UIElement, the base class of the manual viewer's widget library (ui/widget/ui_element.h). The bit hidden freezes the
// bounds.

UIElement::UIElement()
    : offsetX(0), offsetY(0), sizeX(0), sizeY(0), screenX(0), screenY(0), flags(0) {}

UIElement::UIElement(Point pos, Point size)
    : offsetX(0), offsetY(0), sizeX(0), sizeY(0), screenX(0), screenY(0), flags(0) {
    offsetX = pos.x;
    offsetY = pos.y;
    sizeX = size.x;
    sizeY = size.y;
}

// Nothing to release (0x020b7cd0).
void UIElement::release(void *holder) {
}

// Unless the element is hidden, its bounds are the position of the parent plus the offset (0x020b7cd4).
void UIElement::update(void *owner, CtrlPos16 *parentPos) {
    if (bits.hidden) {
        return;
    }
    place(*parentPos);
}

extern "C" void UIElement_calcTopLeft(s16 *out, UIElement *self);
extern "C" BOOL UIElement_isOnScreen(UIElement *self);

// UIElement_isOnScreen(self) (0x020b7d08, provisional name): the top left corner is left of 0x100 and above 0xc0, and the
// rectangle extends past the top left corner (its far corner is positive)
BOOL UIElement_isOnScreen(UIElement *self) {
    BOOL inX;
    BOOL inside;
    s32 x;
    BOOL result;
    s16 topLeft[2];

    UIElement_calcTopLeft(topLeft, self);
    x = topLeft[0];
    result = 0;
    inside = 0;
    inX = 0;
    if (x < 0x100 && topLeft[1] < 0xc0) {
        inside = 1;
    }
    if (inside != 0) {
        if (x + self->sizeX > 0) {
            inX = 1;
        }
    }
    if (inX != 0) {
        if (topLeft[1] + self->sizeY > 0) {
            result = 1;
        }
    }
    return result;
}

// UIElement_updateIsOnScreen(self, pos) (0x020b7d74, provisional name): UIElement_update, then returns whether the
// rectangle is on the screen (nothing is done and FALSE returned while the bounds are frozen)
BOOL UIElement_updateIsOnScreen(UIElement *self, const s16 *pos) {
    if (self->bits.hidden) {
        return FALSE;
    }
    self->screenY = pos[1] + self->offsetY;
    self->screenX = pos[0] + self->offsetX;
    return UIElement_isOnScreen(self);
}

// UIElement_hitTest(self, pos) (0x020b7db4, provisional name): whether the position is inside the object's rectangle. A
// frozen object is never hit.
BOOL UIElement_hitTest(void *obj, s16 *pos) {
    UIElement *self = (UIElement *)obj;
    s16 topLeft[2];

    if (self->bits.hidden) {
        return FALSE;
    }
    s32 sizeX = self->sizeX;
    s32 sizeY = self->sizeY;
    UIElement_calcTopLeft(topLeft, self);
    Rect rect(topLeft[0], topLeft[1], sizeX, sizeY);
    return rect.contains(*(const Point *)pos);
}

// (0x020b7e48)
void UIElement::setOffset(CtrlPos16 *offset) {
    offsetX = offset->x;
    offsetY = offset->y;
}

// (0x020b7e5c)
void UIElement::setSize(CtrlPos16 *size) {
    sizeX = size->x;
    sizeY = size->y;
}

// Shows or hides the element (0x020b7e70).
void UIElement::setEnabled(s32 enabled) {
    bits.hidden = (enabled == 0);
}

// UIElement_updatePressed(self, pos) (0x020b7e94, provisional name): when the bounds are not frozen and bit 1 is clear,
// the hit flag (bit 2) becomes the result of UIElement_hitTest for a copy of pos
void UIElement_updatePressed(void *selfv, s16 *pos) {
    UIElement *self = (UIElement *)selfv;
    s16 point[2];

    if (self->bits.hidden) {
        return;
    }
    if (self->bits.disabled) {
        return;
    }
    point[0] = pos[0];
    point[1] = pos[1];
    self->flags = (self->flags & ~4) | ((UIElement_hitTest(self, point) & 1) << 2);
}

// UIElement_calcTopLeft(out, self) (0x020b7ef8, provisional name): the top left corner, the bound minus half the size
void UIElement_calcTopLeft(s16 *out, UIElement *self) {
    s32 sizeY;
    s32 sizeX;
    s32 halfY;
    s32 halfX;
    s32 y;
    s32 x;

    sizeY = self->sizeY;
    sizeX = self->sizeX;
    halfY = sizeY / 2;
    halfX = sizeX / 2;
    y = self->screenY - halfY;
    x = self->screenX - halfX;
    out[0] = x;
    out[1] = y;
}
