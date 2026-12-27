#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/rect_list.h"
#include "engine/heap_vcall.h"
#include "ui/widget/ui_element.h"

// rect_list_4: functions ItemsPanel_allocRowItems (0x020b9284), ItemsPanel_allocRows (0x020b92d0), ItemsPanel_release (0x020b931c),
// ItemsPanel_freeRows (0x020b9350) and ItemsPanel_freeRowItems (0x020b9368), all matching.

extern "C" void UIPanel_release(void *self, void *holder);

// ItemsPanel_allocRowItems(holder, count) (0x020b9284, provisional name): allocates count halfwords (at least one) from the
// heap of holder and clears them. Returns NULL when the allocation fails.
u16 *ItemsPanel_allocRowItems(void *holder, s32 count) {
    u16 *array;
    u16 *slot;
    u32 i;

    array = (u16 *)NNS_FndAllocFromAllocator(*(void **)holder, (count == 0 ? 1 : count) << 1);
    if (array == NULL) {
        return NULL;
    }
    for (i = 0; i < (u32)count; i++) {
        slot = &array[i];
        if (slot != NULL) {
            *slot = 0;
        }
    }
    return array;
}

// ItemsPanel_allocRows(holder, count) (0x020b92d0, provisional name): allocates count words (at least one) from the
// heap of holder and clears them. Returns NULL when the allocation fails.
u32 *ItemsPanel_allocRows(void *holder, s32 count) {
    u32 *array;
    u32 *slot;
    u32 i;

    array = (u32 *)NNS_FndAllocFromAllocator(*(void **)holder, (count == 0 ? 1 : count) << 2);
    if (array == NULL) {
        return NULL;
    }
    for (i = 0; i < (u32)count; i++) {
        slot = &array[i];
        if (slot != NULL) {
            *slot = 0;
        }
    }
    return array;
}

// ItemsPanel_release(self, holder) (0x020b931c, provisional name): frees the two blocks, then releases the list
extern "C" void ItemsPanel_release(ItemsPanel *self, void *holder);
void ItemsPanel_release(ItemsPanel *self, void *holder) {
    ItemsPanel_freeRowItems(holder, self->rowItems);
    ItemsPanel_freeRows(holder, self->rows);
    UIPanel_release(self, holder);
}

// ItemsPanel_freeRows(holder, block) (0x020b9350, provisional name): frees block when it is not NULL
void ItemsPanel_freeRows(void *holder, void *block) {
    if (block == NULL) {
        return;
    }
    NNS_FndFreeToAllocator(*(void **)holder, block);
}

// ItemsPanel_freeRowItems(holder, block) (0x020b9368, provisional name): the same code as ItemsPanel_freeRows
void ItemsPanel_freeRowItems(void *holder, void *block) {
    if (block == NULL) {
        return;
    }
    NNS_FndFreeToAllocator(*(void **)holder, block);
}
