#ifndef UI_WIDGET_RECT_SLOT3_API_H
#define UI_WIDGET_RECT_SLOT3_API_H

#include "engine/entity.h"
#include "ui/widget/ui_element.h"

// TODO(headers): this declaration of UIStatic_init differs from the shared one; see the header restructure report.
extern "C" void UIStatic_init(void *self);
// TODO(headers): this declaration of UIStatic_setup differs from the shared one;
// see the header restructure report.
extern "C" void UIStatic_setup(void *self, s16 *pos, s16 *size, s32 value);

// rect_slot3: functions ManualButton_setUseAltCell (0x020bbb70), PageHeaderPanel_init (0x020bbb78) and PageHeaderPanel_setup
// (0x020bbba0), provisional names.

extern u8 pageHeaderPanelVtable[];

extern "C" {
void ManualButton_setUseAltCell(void *self, s32 flag);
void PageHeaderPanel_setup(PageHeaderPanel *self, void *owner, s32 value);
}

#endif
