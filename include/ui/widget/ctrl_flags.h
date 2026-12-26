#ifndef UI_WIDGET_CTRL_FLAGS_H
#define UI_WIDGET_CTRL_FLAGS_H

#include "engine/entity.h"
#include "ui/widget/ui_element.h"

extern "C" {
void ManualTocPanel_enablePrevNext(ManualTocPanel *self, s32 a, s32 b);
s32 ManualTocPanel_isMoving(void *self);
}

#endif
