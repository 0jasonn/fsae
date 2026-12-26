#ifndef UI_WIDGET_CTRL_ITEMS_H
#define UI_WIDGET_CTRL_ITEMS_H

// Item list records used by the controller list code (same layouts as src/engine/ctrl_entry.cpp).

#include "engine/functions.h"
#include "ui/widget/ctrl_scroll.h"

// Item of a list of children (0x18 bytes).
typedef struct CtrlRingItem {
    void *pageName;
    void *first;      // 0x04: first child, which starts with a u16 status
    void *heading;
    void **subPageNames;
    void **children;  // 0x10
    u16 count;        // 0x14
} CtrlRingItem;

// Holder at the controller's +0x14: the item array and its length.
typedef struct CtrlRingItemList {
    CtrlRingItem *items;  // 0x00
    u16 count;            // 0x04
} CtrlRingItemList;

extern "C" {
void ItemRing_refresh(void *slider, const CtrlItemEntry *entries, u16 limit, s32 start);
void Ctrl_refreshItemRing(void *self);
}

#endif
