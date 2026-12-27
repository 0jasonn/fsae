#ifndef UI_WIDGET_CTRL_ITEMS_H
#define UI_WIDGET_CTRL_ITEMS_H

// Item list records used by the controller list code (same layouts as src/ui/widget/manual_toc_panel_init.cpp).

#include "engine/functions.h"
#include "ui/widget/ctrl_scroll.h"

extern "C" {
void ItemsPanel_drawChapterRows(void *slider, const CtrlItemEntry *entries, u16 limit, s32 start);
void ManualTocPanel_drawChapters(void *self);
}

#endif
