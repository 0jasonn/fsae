#ifndef UI_WIDGET_RECT_LINKS_H
#define UI_WIDGET_RECT_LINKS_H

// Declarations used by the implementer F units of the rect family (not in engine/functions.h).

#include "types.h"
#include "engine/heap_vcall.h"
#include "ui/widget/rect_list.h"
#include "ui/widget/slider_index_api.h"
#include "ui/widget/ui_element.h"

extern "C" void *UIStatic_create(void *holder);

extern "C" void UIStatic_setup(void *self, s16 *pos, s16 *size, s32 value);
extern "C" void UIPanel_setChildren(void *self, void *holder, void **src, s32 count, s16 *pos, s16 *size);
extern "C" void ScrollIndicator_setHeight(void *self, s32 value);
extern "C" void UIElement_updatePressed(void *self, s16 *pos);

extern "C" void *UIStatic_initCopy(void *self);
extern "C" void *UIPanel_initCopy(void *self);

extern "C" void ScrollIndicator_setup(ScrollIndicator *self, void *holder, void *owner, s16 *pos, s16 value, s16 offset,
                                          const u16 *widths);

#endif
