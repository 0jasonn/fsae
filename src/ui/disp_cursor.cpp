#include "engine/functions.h"
#include "ui/msgwin.h"
#include "ui/message.h"
#include "engine/cockpit_state.h"

// Index of the slot's top left tile in the 32 tile wide map
static inline int WindowSlot_getTileIndex(const WindowSlot *slot) { return slot->tileX + (slot->tileY << 5); }

// dispEnqCursor() (0x0204b084): while a selection window is open, draws the two tiles of the selection arrow at the
// current choice in the tile map of the current window bank.
#pragma opt_propagation off
void dispEnqCursor(void) {
    s8 choice;
    u8 bank;
    int pos;
    u16 *tiles;
    const WindowSlot *slot;

    if (data_0217d358[0] < 2) {
        return;
    }
    choice = data_0217d358[3];
    if (data_0217d360[choice] > 2) {
        return;
    }
    bank = cockpitState.bufferIndex;
    slot = &data_0216efe0[bank];
    tiles = (u16 *)data_021361a0[bank] + WindowSlot_getTileIndex(slot);
    pos = data_0217d35c[(u8)choice] + (data_0217d360[(u8)choice] << 5) + 0x21;
    (tiles + pos)[0] = 0x8d;
    (tiles + pos)[0x20] = 0x8e;
}
#pragma opt_propagation reset

// dispCursor() (0x0204b120): while the message window is open (windowMode 2) and the cursor is drawn (cursorState bit 4),
// writes the cursor tile 0x8f one column left of the bottom right corner of the window into the tile map of the
// current window bank.
void dispCursor(void) {
    u8 bank;
    int pos;
    u16 *tiles;

    if ((messageBox.cursorState & 0x10) == 0) {
        return;
    }
    if (messageBox.windowMode != 2) {
        return;
    }
    bank = cockpitState.bufferIndex;
    pos = (data_0216efe0[bank].width - 2) + ((data_0216efe0[bank].height + 1) << 5);
    tiles = (u16 *)(data_021361a0[bank]);
    tiles += data_0216efe0[bank].tileX + (data_0216efe0[bank].tileY << 5);
    u8 *dst = (u8 *)tiles;
    dst += pos << 1;
    *(u16 *)dst = 0x8f;
}
