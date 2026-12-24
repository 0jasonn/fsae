#include "engine/functions.h"
#include "engine/cockpit_state.h"
#include "ui/message.h"
#include "ui/msgwin.h"
#include "global.h"
#include "types.h"

// MessageFrameClear (0x0204ae7c): fills the border of a width x height message frame (top and bottom rows, then the
// left and right columns) with one tile attribute.
void MessageFrameClear(u16 *tiles, s16 width, s16 height, u16 attr) {
    s32 rowOffset;
    u16 *bottom;
    u16 *top;
    u16 *bottomCursor;

    rowOffset = height * 32;
    bottom = tiles + 32 + rowOffset;
    tiles[0] = attr;
    tiles[rowOffset + 32] = attr;
    top = tiles + 1;
    bottomCursor = bottom + 1;
    if (width > 0) {
        width -= 2;
        tiles[1] = attr;
        bottom[1] = attr;
        top = tiles + 2;
        bottomCursor = bottom + 2;
        while (width-- > 0) {
            *top++ = attr;
            *bottomCursor++ = attr;
        }
        *top++ = attr;
        *bottomCursor++ = attr;
    }
    *top = attr;
    *bottomCursor = attr;
    if (height <= 0) {
        return;
    }
    height -= 2;
    tiles[32] = attr;
    top[32] = attr;
    tiles += 64;
    top += 64;
    while (height-- > 0) {
        *top = attr;
        top += 32;
        *tiles = attr;
        tiles += 32;
    }
    *tiles = attr;
    *top = attr;
}

// dispString() (0x0204af64): writes the text rows of the message window into the tile map of the current window buffer.
// A row without a queued line is filled with the blank tile 0xf, the others get a running character index and the
// attribute cell of the text; the text canvas is uploaded to VRAM at the end
void dispString(void) {
    u8 bank;
    WindowSlot *slot;
    u8 width;
    int height;
    int row;
    u16 *tiles;

    bank = cockpitState.bufferIndex;
    slot = &data_0216efe0[bank];
    width = slot->width;
    if (width == 0 || (height = slot->height) == 0) {
        return;
    }
    tiles = (u16 *)(data_021361a0[bank] + ((slot->tileX + (slot->tileY << 5) + 1) << 1));
    row = (4 - height) / 2;
    for (int y = 0; y < height; y++) {
        u16 charIndex = messageBox.lineQueue[row];
        tiles += 0x20;
        if (charIndex == 0) {
            for (int x = 0; x < width; x++) {
                tiles[x] = 0xf;
            }
        } else {
            for (int x = 0; x < width; x++) {
                tiles[x] = charIndex | (messageBox.cellRows[row][x] << 8);
                charIndex++;
            }
        }
        row++;
    }
    func_020845b0(0x06015200, data_021371a0, 0xe00);
}
