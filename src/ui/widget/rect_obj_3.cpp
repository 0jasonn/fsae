#include "engine/functions.h"
#include "ui/widget/rect_list.h"
#include "ui/widget/tilebuf.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ui_element.h"
#include "ui/widget/rect_obj.h"

// rect_obj_3: functions UIElement_isOnScreen (0x020b7d08), UIElement_updateIsOnScreen (0x020b7d74) and
// UIElement_hitTest (0x020b7db4).
// They follow UIElement_update (rect_obj_2.cpp). UIElement_calcTopLeft (0x020b7ef8) is in rect_obj_4.cpp.

extern "C" void UIElement_calcTopLeft(s16 *out, UIElement *self);

// UIElement_isOnScreen(self) (0x020b7d08, provisional name): the top left corner is left of 0x100 and above 0xc0, and the
// rectangle extends past the top left corner (its far corner is positive)
extern "C" BOOL UIElement_isOnScreen(UIElement *self);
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
