#ifndef UI_WIDGET_CTRL_TOUCH_H
#define UI_WIDGET_CTRL_TOUCH_H

#include "ui/widget/ui_element.h"
#include "ui/widget/menu.h"
#include "engine/functions.h"
#include "ui/widget/ctrl_select.h"

extern "C" {
s32 ManualTocPanel_handleTouch(ManualTocPanel *self, MenuEvent *result, const MenuInput *touch);
void UIElement_updatePressed(void *self, s16 *pos);
}

#endif
