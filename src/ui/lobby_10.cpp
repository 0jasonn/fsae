#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/lobby.h"
#include "ui/widget/tile_row_api.h"
#include "ui/widget/tilebuf.h"
#include "ui/widget/ntpg_layout.h"

// Functions in this file (provisional names):
//   lobby_callWithZeroPos (0x020b5214), lobby_stepAndCall (0x020b523c), lobby_fillTileRows (0x020b5264)

// lobby_callWithZeroPos(self, arg) (0x020b5214, provisional name): when the pane tree of self exists, calls
// Pane_setOffsetTree with it, arg and a zero position (two halfwords)
void lobby_callWithZeroPos(NTPGLayout *self, void *arg) {
    s16 pos[2];

    if (self->root == NULL) {
        return;
    }
    pos[0] = 0;
    pos[1] = 0;
    Pane_setOffsetTree(self->root, arg, pos);
}

// lobby_stepAndCall(self, arg) (0x020b523c, provisional name): calls lobby_fillTileRows and then Pane_visitTree with the pane
// tree of self when it exists
void lobby_stepAndCall(NTPGLayout *self, void *arg) {
    lobby_fillTileRows(self, arg);
    if (self->root == NULL) {
        return;
    }
    Pane_visitTree(self->root, arg);
}

// lobby_fillTileRows(self, buffer) (0x020b5264, provisional name): fills the rows of the buffer above the lower edge of
// self with its tile
void lobby_fillTileRows(void *self, const void *arg) {
    const TileBuffer *buffer;
    s16 y;
    u16 *row;
    u16 tile;
    s16 end;
    const NTPGLayout *source;
    s16 x;
    source = (const NTPGLayout *)self;
    buffer = (const TileBuffer *)arg;

    tile = source->backgroundColor | 0x8000;
    end = source->minHeight;
    if (source->height >= end) {
        end = source->height;
    }
    if (buffer->bounds.bottom <= end) {
        end = buffer->bounds.bottom;
    }
    for (y = buffer->bounds.top; y < end; y++) {
        row = TileBuffer_getRow((void *)arg, y);
        for (x = buffer->bounds.left; x < buffer->bounds.right; x++) {
            row[x] = tile;
        }
    }
}
