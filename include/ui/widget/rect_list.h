#ifndef UI_WIDGET_RECT_LIST_H
#define UI_WIDGET_RECT_LIST_H

#include "engine/entity.h"
#include "ui/widget/ui_element.h"

extern "C" {
u16 *ItemsPanel_allocRowItems(void *holder, s32 count);
u32 *ItemsPanel_allocRows(void *holder, s32 count);
void ItemsPanel_freeRows(void *holder, void *block);
void ItemsPanel_freeRowItems(void *holder, void *block);
void **UIPanel_allocChildren(void *holder, s32 count);
void UIPanel_freeChildren(void *holder, void *block);
BOOL UIElement_hitTest(void *self, s16 *pos);
s32 ScrollButton_findHit(void **items, s32 count, s16 *pos);
}

extern u8 objButtonVtable[];

#endif
