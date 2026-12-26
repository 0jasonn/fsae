#ifndef UI_WIDGET_RECT_OBJ_H
#define UI_WIDGET_RECT_OBJ_H

#include "engine/entity.h"
#include "ui/widget/ui_element.h"

extern "C" {
UIElement *UIElement_initWithRect(UIElement *self, const s16 *pos, const s16 *size);
BOOL UIElement_updateIsOnScreen(UIElement *self, const s16 *pos);
}

extern u8 uiElementVtable[];

#endif
