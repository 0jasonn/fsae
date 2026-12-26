#ifndef UI_WIDGET_TILE_MAP_H
#define UI_WIDGET_TILE_MAP_H

#include "engine/entity.h"
#include "ui/widget/tile_record.h"

extern "C" {
s32 TexelPicker_pick(void *self);
}

extern u8 directTexelPickerVtable[];

#endif
