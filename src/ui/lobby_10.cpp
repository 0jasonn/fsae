#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/lobby.h"
#include "ui/widget/tile_row_api.h"
#include "ui/widget/tilebuf.h"

// Functions in this file (provisional names):
//   lobby_callWithZeroPos (0x020b5214), lobby_stepAndCall (0x020b523c), lobby_fillTileRows (0x020b5264)

// lobby_callWithZeroPos(self, arg) (0x020b5214, provisional name): when the object at +4 of self exists, calls
// Pane_setOffsetTree with it, arg and a zero position (two halfwords)
extern "C" void lobby_callWithZeroPos(void *self, void *arg);
void lobby_callWithZeroPos(void *self, void *arg) {
    s16 pos[2];

    if (*(void **)((u8 *)self + 4) == NULL) {
        return;
    }
    pos[0] = 0;
    pos[1] = 0;
    Pane_setOffsetTree(*(void **)((u8 *)self + 4), arg, pos);
}

// lobby_stepAndCall(self, arg) (0x020b523c, provisional name): calls lobby_fillTileRows and then Pane_visitTree with the object
// at +4 of self when it exists
void lobby_stepAndCall(void *self, void *arg) {
    lobby_fillTileRows(self, arg);
    if (*(void **)((u8 *)self + 4) == NULL) {
        return;
    }
    Pane_visitTree(*(void **)((u8 *)self + 4), arg);
}

namespace {
// Fields of the layout object read by lobby_fillTileRows
struct FillSource {
    u8 unk_00[0xa];
    s16 minBottom; // 0x0a
    u16 tile;      // 0x0c
    u8 unk_0e[0xe];
    s16 bottom;    // 0x1c
};

// The tile buffer keeps its bounds at +8 (see TileBuffer_fillRect)
struct TileBufferBounds {
    u8 unk_00[8];
    Rect bounds; // 0x08
};
}

// lobby_fillTileRows(self, buffer) (0x020b5264, provisional name): fills the rows of the buffer above the lower edge of
// self with its tile
void lobby_fillTileRows(void *self, const void *arg) {
    const TileBufferBounds *buffer;
    s16 y;
    u16 *row;
    u16 tile;
    s16 end;
    const FillSource *source;
    s16 x;
    source = (const FillSource *)self;
    buffer = (const TileBufferBounds *)arg;

    tile = source->tile | 0x8000;
    end = source->bottom;
    if (source->minBottom >= end) {
        end = source->minBottom;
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
