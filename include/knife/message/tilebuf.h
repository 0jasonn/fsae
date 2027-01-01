#ifndef KNIFE_MESSAGE_TILEBUF_H
#define KNIFE_MESSAGE_TILEBUF_H

#include "engine/functions.h"
#include "ui/widget/tile_row_api.h"
#include "ui/widget/tilebuf.h"

// Copies the present texels of the texture src into the tile buffer self at pos
extern "C" {
void TileBuffer_blitMap(void *self, Point pos, void **src);
}

#endif
