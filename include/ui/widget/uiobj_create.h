#ifndef UI_WIDGET_UIOBJ_CREATE_H
#define UI_WIDGET_UIOBJ_CREATE_H

// Heap-allocated UI objects: the create helpers that allocate a record from the heap of a holder and initialise it.
// The func_ addresses are provisional names from the allocator/initializer call pattern; see scratch/agentD/renames.txt.

#include "types.h"
#include "engine/heap_vcall.h"

extern "C" {

void UIElement_init(void *self);
void *UIPanel_initCopy(void *self);
void *ItemsPanel_init(void *self);
void *ManualTocPanel_init(void *self);
void *Page_init(void *self);
void *PageHeaderPanel_init(void *self);
void *TocChapterList_clear(void *self);

void *ScrollButton_create(void *holder);
void *UIPanel_create(void *holder);
void *UIElement_createWithRect(void *holder, const s16 *position, const s16 *size);
void *ItemsPanel_create(void *holder);
void *ManualTocPanel_create(void *holder);
void *Page_create(void *holder);
void *ScrollIndicator_create(void *holder);
void *PageHeaderPanel_create(void *holder);
void *ResPlayerPool_create(void *holder);
void *TocChapterList_create(void *holder);
s32 TocChapterList_load(struct TocChapterList *self, void *arg, void *obj, void *holder); // rect_item_2.cpp
}

#endif
