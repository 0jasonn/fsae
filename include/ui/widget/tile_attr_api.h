#ifndef UI_WIDGET_TILE_ATTR_API_H
#define UI_WIDGET_TILE_ATTR_API_H

// Functions defined in src/engine/tile_attr*.cpp.

#include "engine/entity.h"

extern "C" {
u16 Palette256TexelPicker_pick(void *self, const s16 *pos);
}

#endif
