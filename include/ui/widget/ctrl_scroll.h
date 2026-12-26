#ifndef UI_WIDGET_CTRL_SCROLL_H
#define UI_WIDGET_CTRL_SCROLL_H

#include "engine/functions.h"
#include "ui/widget/ui_element.h"

// Item entry returned by the getter (ManualTocPanel_getChapterRow, 8 bytes)
typedef struct CtrlItemEntry {
    void *obj;
    u8 flag;
} CtrlItemEntry;

extern "C" {
void ManualTocPanel_animate(ManualTocPanel *self);
void ManualTocPanel_updateOffsetTarget(void *self);
void ObjButton_countDown(void *list);
CtrlItemEntry ManualTocPanel_getChapterRow(void *list, s16 index);
s32 ItemsPanel_stepScroll(ItemsPanel *slider, CtrlItemEntry (*getter)(void *, s16), void *itemList);
void ItemsPanel_drawChapterRow(ItemsPanel *slider, const CtrlItemEntry &entry, s32 index);
}

#endif
