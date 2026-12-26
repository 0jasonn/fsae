#ifndef UI_WIDGET_RECT_GEOM_COPY_API_H
#define UI_WIDGET_RECT_GEOM_COPY_API_H

// Functions defined in src/engine/rect_geom_copy*.cpp.

#include "engine/entity.h"

extern "C" {
void ObjButton_setup(void *self, s16 *pos, s16 *size, s32 value); // rect_list_2.cpp
void ManualButton_setup(void *self, s16 *pos, s16 *size, s32 value, s32 a20, s32 a24);
}

#endif
