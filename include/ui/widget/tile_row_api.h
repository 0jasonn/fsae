#ifndef UI_WIDGET_TILE_ROW_API_H
#define UI_WIDGET_TILE_ROW_API_H

// Row lookup of a tile buffer (src/ui/widget/texel_picker.cpp).

#include "engine/entity.h"

extern "C" {
u16 *TileBuffer_getRow(void *self, u32 index);
}

#endif
