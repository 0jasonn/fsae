#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/heap_vcall.h"
#include "ui/widget/ui_element.h"

// UIPanel of the manual viewer's widget library (ui/widget/ui_element.h): an element with children.

UIPanel::UIPanel() : children(NULL), childCount(0) {}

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

// Deletes the children and frees their array (0x020b8138).
void UIPanel::release(void *holder) {
    s32 i;

    for (i = 0; i < childCount; i++) {
        UIPanel_deleteChild(holder, children[i]);
    }
    UIPanel_freeChildren(holder, children);
    UIElement::release(holder);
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

// Unless the panel is hidden, moves its bounds to the position of the parent plus its offset and updates every child there
// (0x020b81dc).
void UIPanel::update(void *owner, CtrlPos16 *parentPos) {
    CtrlPos16 bounds;
    s32 i;

    if (bits.hidden) {
        return;
    }
    place(*parentPos);
    for (i = 0; i < childCount; i++) {
        bounds.x = screenX;
        bounds.y = screenY;
        children[i]->update(owner, &bounds);
    }
}
