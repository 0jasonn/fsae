#include "engine/functions.h"
#include "ui/widget/rect_list.h"
#include "global.h"
#include "types.h"
#include "ui/widget/ui_element.h"
#include "ui/widget/rect_obj.h"

// rect_obj_4: functions UIElement_setOffset (0x020b7e48), UIElement_setSize (0x020b7e5c), UIElement_setEnabled (0x020b7e70),
// UIElement_updatePressed (0x020b7e94), UIElement_calcTopLeft (0x020b7ef8), UIStatic_init (0x020b7f28),
// UIStatic_initCopy (0x020b7f50), UIStatic_setup (0x020b7f78) and UIStatic_update (0x020b7fa0),
// all matching. UIStatic_seek (0x020b7fec) is parked in scratch/agentF/nonmatching; rect_obj_5.cpp has the rest.
// uiStaticVtable is the vtable of the class UIStatic.

extern u8 uiStaticVtable[];

extern "C" void UIElement_init(UIElement *self);
extern "C" void UIElement_calcTopLeft(s16 *out, UIElement *self);
extern "C" void ResPlayerPool_draw(void *owner, s32 value, s32 x, s32 y);

// UIElement_setOffset(self, pos) (0x020b7e48, provisional name): the offset is the position
extern "C" void UIElement_setOffset(UIElement *self, s16 *pos);
void UIElement_setOffset(UIElement *self, s16 *pos) {
    self->offsetX = pos[0];
    self->offsetY = pos[1];
}

// UIElement_setSize(self, size) (0x020b7e5c, provisional name): stores the size
extern "C" void UIElement_setSize(UIElement *self, s16 *size);
void UIElement_setSize(UIElement *self, s16 *size) {
    self->sizeX = size[0];
    self->sizeY = size[1];
}

// UIElement_setEnabled(self, value) (0x020b7e70, provisional name): the frozen bit is set when value is zero
extern "C" void UIElement_setEnabled(UIElement *self, s32 value);
void UIElement_setEnabled(UIElement *self, s32 value) {
    self->bits.hidden = (value == 0);
}

// UIElement_updatePressed(self, pos) (0x020b7e94, provisional name): when the bounds are not frozen and bit 1 is clear,
// the hit flag (bit 2) becomes the result of UIElement_hitTest for a copy of pos
extern "C" void UIElement_updatePressed(UIElement *self, s16 *pos);
void UIElement_updatePressed(UIElement *self, s16 *pos) {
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

// UIStatic_init(self) (0x020b7f28, provisional name): UIElement_init with the vtable uiStaticVtable and the field
// at +0x14 set to -1. Returns self.
extern "C" void *UIStatic_init(UIStatic *self);
void *UIStatic_init(UIStatic *self) {
    UIElement_init(self);
    *(void **)self = uiStaticVtable;
    self->cellSlot = -1;
    return self;
}

// UIStatic_initCopy(self) (0x020b7f50, provisional name): the same code as UIStatic_init (a second copy)
extern "C" void *UIStatic_initCopy(UIStatic *self);
void *UIStatic_initCopy(UIStatic *self) {
    UIElement_init(self);
    *(void **)self = uiStaticVtable;
    self->cellSlot = -1;
    return self;
}

// UIStatic_setup(self, pos, size, value) (0x020b7f78, provisional name): offset from pos, size from size and
// the field at +0x14 from value
extern "C" void UIStatic_setup(UIStatic *self, s16 *pos, s16 *size, s32 value);
void UIStatic_setup(UIStatic *self, s16 *pos, s16 *size, s32 value) {
    self->offsetX = pos[0];
    self->offsetY = pos[1];
    self->sizeX = size[0];
    self->sizeY = size[1];
    self->cellSlot = value;
}

// UIStatic_update(self, owner, pos) (0x020b7fa0, provisional name): when UIElement_updateIsOnScreen is TRUE,
// calls ResPlayerPool_draw with the owner, the field at +0x14 and the bounds in 8.8 fixed point
extern "C" void UIStatic_update(UIStatic *self, void **owner, s16 *pos);
void UIStatic_update(UIStatic *self, void **owner, s16 *pos) {
    s16 point[2];

    point[0] = pos[0];
    point[1] = pos[1];
    if (UIElement_updateIsOnScreen(self, point) == FALSE) {
        return;
    }
    ResPlayerPool_draw(*owner, self->cellSlot, self->screenX << 12, self->screenY << 12);
}
