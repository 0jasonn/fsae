#ifndef UI_WIDGET_RECT_CREATE_H
#define UI_WIDGET_RECT_CREATE_H

// Declarations for the rect-family create/init helpers matched in src/wip/D/rect_create.cpp.

#include "types.h"
#include "engine/heap_vcall.h"
#include "ui/widget/ui_element.h"

extern "C" {
void *ObjButton_initCopy(void *self);
void *UIStatic_initCopy(void *self);
void *UIPanel_init(void *self);
void *ScrollIndicator_init(ScrollIndicator *self);
void *ManualButton_init(void *self);
void *ObjButton_create(void *holder);
}

#endif
