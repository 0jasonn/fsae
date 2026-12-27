#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "ui/widget/rect_obj.h"
#include "ui/widget/ui_element.h"
#include "ui/widget/rect_list.h"
#include "ui/widget/tilebuf.h"
#include "ui/widget/rectobj_link.h"
#include "engine/heap_vcall.h"
#include "engine/table_set_api.h"

// The base classes of the manual viewer's widget library (ui/widget/ui_element.h): UIElement, UIStatic and UIPanel.
// Bit 0 of the flag byte (hidden) freezes the bounds. The constructors store the vtables by hand.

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

// UIElement_release(self, holder) (0x020b7cd0, provisional name): does nothing
extern "C" void UIElement_release(UIElement *self, void *holder);
void UIElement_release(UIElement *self, void *holder) {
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

extern u8 uiStaticVtable[];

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
void *UIStatic_init(void *selfv) {
    UIStatic *self = (UIStatic *)selfv;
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
void UIStatic_setup(void *selfv, s16 *pos, s16 *size, s32 value) {
    UIStatic *self = (UIStatic *)selfv;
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
    ResPlayerPool_draw((ResPlayerPool *)*owner, self->cellSlot, self->screenX << 12, self->screenY << 12);
}

// Selects frame arg of the element's cell animation.
void UIStatic_seek(void *selfv, void *ctx, s32 arg) {
    UIStatic *self = (UIStatic *)selfv;

    ResPlayerPool_seek((u8 *)ctx, self->cellSlot, arg);
}

extern u8 uiPanelVtable[];

// UIStatic_advance(self, arg) (0x020b8004, provisional name): ResPlayerPool_advance((u8 *)arg, field at +0x14, 0x1000)
extern "C" void UIStatic_advance(UIStatic *self, void *arg);
void UIStatic_advance(UIStatic *self, void *arg) {
    ResPlayerPool_advance((u8 *)arg, self->cellSlot, 0x1000);
}

// UIPanel_init(self) (0x020b8020, provisional name): UIElement_init with the vtable uiPanelVtable, the field at +0x14
// and the halfword at +0x18 cleared. Returns self.
void *UIPanel_init(void *selfv) {
    UIPanel *self = (UIPanel *)selfv;
    UIElement_init(self);
    *(void **)self = uiPanelVtable;
    self->children = 0;
    self->childCount = 0;
    return self;
}

// UIPanel_initCopy(self) (0x020b804c, provisional name): the same code as UIPanel_init (a second copy)
extern "C" void *UIPanel_initCopy(UIPanel *self);
void *UIPanel_initCopy(UIPanel *self) {
    UIElement_init(self);
    *(void **)self = uiPanelVtable;
    self->children = 0;
    self->childCount = 0;
    return self;
}

// UIPanel_setChildren(self, holder, src, count, pos, size) (0x020b8078, provisional name): allocates the item array
// of count pointers, copies src into it, and sets the offset from pos and the size from size
void UIPanel_setChildren(void *selfv, void *holder, void **src, s32 count, s16 *pos, s16 *size) {
    UIPanel *self = (UIPanel *)selfv;
    s32 i;

    self->children = (UIElement **)UIPanel_allocChildren(holder, count);
    self->childCount = count;
    for (i = 0; i < count; i++) {
        self->children[i] = (UIElement *)src[i];
    }
    self->offsetX = pos[0];
    self->offsetY = pos[1];
    self->sizeX = size[0];
    self->sizeY = size[1];
}

// UIPanel_allocChildren(holder, count) (0x020b80ec, provisional name): allocates count pointers (at least one) from
// the heap of holder and clears them. Returns NULL when the allocation fails.
void **UIPanel_allocChildren(void *holder, s32 count) {
    void **array;
    void **slot;
    u32 i;

    array = (void **)NNS_FndAllocFromAllocator(*(void **)holder, (count == 0 ? 1 : count) << 2);
    if (array == NULL) {
        return NULL;
    }
    for (i = 0; i < (u32)count; i++) {
        slot = &array[i];
        if (slot != NULL) {
            *slot = NULL;
        }
    }
    return array;
}

// UIPanel_release(self, holder) (0x020b8138, provisional name): deletes every item, frees the array, then
// calls UIElement_release
extern "C" void UIPanel_release(UIPanel *self, void *holder);
void UIPanel_release(UIPanel *self, void *holder) {
    s32 i;

    for (i = 0; i < self->childCount; i++) {
        UIPanel_deleteChild(holder, self->children[i]);
    }
    UIPanel_freeChildren(holder, self->children);
    UIElement_release(self, holder);
}

// UIPanel_freeChildren(holder, block) (0x020b8190, provisional name): frees block when it is not NULL
void UIPanel_freeChildren(void *holder, void *block) {
    if (block == NULL) {
        return;
    }
    NNS_FndFreeToAllocator(*(void **)holder, block);
}

// Releases a child through its first vtable slot, then frees its storage from the holder's heap.
void UIPanel_deleteChild(void *holder, void *obj) {
    if (obj == NULL) {
        return;
    }
    ((UIElement *)obj)->release(holder);
    NNS_FndFreeToAllocator(*(void **)holder, obj);
}

// UIPanel_update(self, arg, pos) (0x020b81dc, provisional name): unless the list is frozen, moves its bounds to pos
// plus its offset and updates every item there
extern "C" void UIPanel_update(UIPanel *self, void *arg, const s16 *pos);
void UIPanel_update(UIPanel *self, void *arg, const s16 *pos) {
    s16 bounds[2];
    s32 i;

    if (self->bits.hidden) {
        return;
    }
    self->screenY = pos[1] + self->offsetY;
    self->screenX = pos[0] + self->offsetX;
    for (i = 0; i < self->childCount; i++) {
        bounds[0] = self->screenX;
        bounds[1] = self->screenY;
        self->children[i]->update(arg, (const CtrlPos16 *)bounds);
    }
}
