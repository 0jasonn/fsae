#ifndef UI_WIDGET_SLIDER_INDEX_API_H
#define UI_WIDGET_SLIDER_INDEX_API_H

#include "engine/entity.h"

extern "C" {
s32 ItemsPanel_select(void *self, s32 value);
s32 ItemsPanel_showSelected(void *self);
}

#endif
