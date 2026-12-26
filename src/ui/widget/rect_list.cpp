#include "engine/functions.h"
#include "ui/widget/uiobj_create.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_list.h"
#include "engine/heap_vcall.h"
#include "ui/widget/ui_element.h"

// rect_list: functions UIPanel_setChildren (0x020b8078), UIPanel_allocChildren (0x020b80ec), UIPanel_release
// (0x020b8138), UIPanel_freeChildren (0x020b8190), UIPanel_deleteChild (0x020b81a8) and
// UIPanel_update (0x020b81dc), all matching.

extern "C" void UIElement_release(void *self, void *arg);
extern "C" BOOL UIElement_updateIsOnScreen(void *self, s16 *pos);
extern "C" void ResPlayerPool_seek(void *owner, void *value, s32 kind);
extern "C" void ResPlayerPool_draw(void *owner, void *value, s32 x, s32 y);

// UIPanel_setChildren(self, holder, src, count, pos, size) (0x020b8078, provisional name): allocates the item array
// of count pointers, copies src into it, and sets the offset from pos and the size from size
extern "C" void UIPanel_setChildren(UIPanel *self, void *holder, void **src, s32 count, s16 *pos, s16 *size);
void UIPanel_setChildren(UIPanel *self, void *holder, void **src, s32 count, s16 *pos, s16 *size) {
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

    array = (void **)Heap_VirtualAlloc(*(void **)holder, (count == 0 ? 1 : count) << 2);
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
    Heap_VirtualFree(*(void **)holder, block);
}

// Releases a child through its first vtable slot, then frees its storage from the holder's heap.
void UIPanel_deleteChild(void *holder, void *obj) {
    if (obj == NULL) {
        return;
    }
    ((UIElement *)obj)->release(holder);
    Heap_VirtualFree(*(void **)holder, obj);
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
