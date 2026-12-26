#ifndef UI_WIDGET_CTRL_SELECT_H
#define UI_WIDGET_CTRL_SELECT_H

// Declarations for the cursor code of the table of contents (ManualTocPanel). Callees that are not in engine/functions.h
// are declared here; the reviewer moves the shared ones.

#include "engine/functions.h"
#include "types.h"
#include "ui/widget/ctrl_items.h"
#include "ui/widget/ui_element.h"

extern "C" {
void UIStatic_seek(void *obj, void *arg, s32 value);
void ManualTocPanel_setMode(void *self, u16 mode);
void ManualTocPanel_moveCursor(void *self, s32 flag);
void ManualTocPanel_selectChapter(void *self, s32 value);
void ManualTocPanel_selectSubPage(void *self, s32 value);
void ManualTocPanel_setGuideShown(void *self, s32 flag);
s32 ManualTocPanel_selectNext(void *self);
void Ctrl_updatePosition(void *self, const s16 *delta);
void ManualTocPanel_update(ManualTocPanel *self, s32 arg, const s16 *pos);
s32 ManualTocPanel_selectPrev(void *self);
s32 TocChapter_getFirstSubPage(void *self);
}

#endif
