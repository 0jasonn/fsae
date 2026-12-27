#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/lobby.h"
#include "ui/widget/tile_row_api.h"
#include "ui/widget/tilebuf.h"
#include "ui/widget/ntpg_layout.h"

// Functions in this file (provisional names):
//   Page_setPaneOffsets (0x020b5214), Page_draw (0x020b523c), Page_fillBackground (0x020b5264)

// Page_setPaneOffsets(self, arg) (0x020b5214, provisional name): when the pane tree of self exists, calls
// Pane_setOffsetTree with it, arg and a zero position (two halfwords)
void Page_setPaneOffsets(NTPGLayout *self, void *arg) {
    s16 pos[2];

    if (self->root == NULL) {
        return;
    }
    pos[0] = 0;
    pos[1] = 0;
    Pane_setOffsetTree(self->root, arg, pos);
}

// Page_draw(self, arg) (0x020b523c, provisional name): calls Page_fillBackground and then Pane_visitTree with the pane
// tree of self when it exists
void Page_draw(NTPGLayout *self, void *arg) {
    Page_fillBackground(self, arg);
    if (self->root == NULL) {
        return;
    }
    Pane_visitTree(self->root, arg);
}

// Page_fillBackground(self, buffer) (0x020b5264, provisional name): fills the rows of the buffer above the lower edge of
// self with its tile
void Page_fillBackground(void *self, const void *arg) {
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
