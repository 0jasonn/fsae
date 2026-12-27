#include "engine/functions.h"
#include "ui/message.h"
#include "game/cockpit.h"
#include "global.h"
#include "engine/cockpit_state.h"
#include "types.h"
#include "engine/message_request.h"
#include "ui/msgwin.h"

// Message and telop window: deleteWindow, telopUpdate, telopWindow, telopFrame, telopString, statusUpdate,
// msgWinSizeChange, createWindow, MessageFrameDisp.

// deleteWindow (0x0204a778): clears the tile rows of the current telop slot from its first row down, and the tile
// rectangle of the message slot, then asks for a map refresh.
void deleteWindow(void) {
    int col;
    u16 *tiles;
    int row;
    u8 slotIndex = cockpitState.bufferIndex;
    WindowSlot *slot = &telopDrawnWindowSlots[slotIndex];
    if (slot->active != 0) {
        slot->active = 0;
        int firstRow = slot->tileY;
        tiles = (u16 *)(hudTileMap[slotIndex] + firstRow * 0x40);
        row = 0x18 - firstRow;
        do {
            for (col = 0; col < 0x18; col++) {
                tiles[col] = 0;
            }
            tiles += 0x20;
            row--;
        } while (row > 0);
        CockpitRequestRedraw();
    }
    slotIndex = cockpitState.bufferIndex;
    slot = &msgDrawnWindowSlots[slotIndex];
    if (slot->active != 0) {
        slot->active = 0;
        tiles = (u16 *)(hudTileMap[slotIndex] + ((slot->tileX + slot->tileY * 0x20) << 1));
        row = slot->height + 2;
        do {
            for (col = 0; col < slot->width + 2; col++) {
                tiles[col] = 0;
            }
            tiles += 0x20;
            row--;
        } while (row > 0);
        CockpitRecovery(slot->tileY, slot->height);
        CockpitRequestRedraw();
    }
}

// Needs the proposed KNIFE_MSGSYS change: `u8 drawFlags` at 0x10 becomes `TelopDrawBits draw` (5-bit position field).

// Moves the telop scroll position by delta (5-bit field at telopBox + 0x10), clamps it to 0x15..0x18 (returns 1 when it was
// clamped) and publishes the position as tileY and height of the telop window slot.
int telopUpdate(s32 delta) {
    u8 slot;
    int result = 0;

    TelopDrawBits *draw = &telopBox.draw;
    draw->pos += (u8)delta;
    if (telopBox.draw.pos <= 0x15) {
        telopBox.draw.pos = 0x15;
        result = 1;
    } else if (telopBox.draw.pos >= 0x18) {
        telopBox.draw.pos = 0x18;
        result = 1;
    }
    slot = cockpitState.bufferIndex;
    telopWindowSlots[slot].tileY = telopBox.draw.pos;
    telopWindowSlots[slot].height = 0x18 - telopBox.draw.pos;
    telopWindowSlots[slot].active = 1;
    return result;
}

// telopWindow() (0x0204a93c): draws the pending telop window (frame, then one or two text lines by mode), copies the slot
// to its secondary slot and clears the pending flag.
void telopWindow(void) {
    u8 slotIndex = cockpitState.bufferIndex;
    s8 mode;
    u16 *tiles;

    if (telopWindowSlots[slotIndex].active == 0) {
        return;
    }
    tiles = (u16 *)(hudTileMap[slotIndex] + 0x5c0);
    mode = telopWindowSlots[slotIndex].height;
    telopFrame(mode, tiles);
    tiles += 2;
    switch (mode) {
    case 3:
        telopString(tiles, 1);
        tiles -= 0x20;
    case 2:
        telopString(tiles, 0);
        break;
    }
    slotIndex = cockpitState.bufferIndex;
    ((u32 *)&telopDrawnWindowSlots[slotIndex])[0] = ((u32 *)&telopWindowSlots[slotIndex])[0];
    ((u32 *)&telopDrawnWindowSlots[slotIndex])[1] = ((u32 *)&telopWindowSlots[slotIndex])[1];
    telopWindowSlots[slotIndex].active = 0;
    CockpitRequestRedraw();
}

// Writes the frame tiles of the telop window; type 1 has no top rows, types 2 and 3 add one or two more
void telopFrame(s8 type, u16 *tiles) {
    int i;

    switch (type) {
    case 3:
        tiles[0] = 0x59;
        tiles[1] = 0x5a;
        tiles[0x17] = 0x5d;
        tiles -= 0x20;
        /* fallthrough */
    case 2:
        tiles[0] = 0x57;
        tiles[1] = 0x58;
        tiles[0x17] = 0x5d;
        tiles -= 0x20;
        /* fallthrough */
    case 1:
        break;
    default:
        return;
    }
    tiles[0] = 0x45b;
    for (i = 0; i < 0x16; i++) {
        tiles[i + 1] = 0x5b;
    }
    tiles[0x17] = 0x5c;
}

extern u8 telopLineCharCodes[];

// telopString (0x0204aa84): writes one line of telop text (21 tiles) at dst: blank tiles (0xf) when the line index has
// no start code, else each tile is the running code (starting at telopLineCharCodes[index]) plus the cell byte of
// that column in the high byte.
void telopString(u16 *tiles, u8 index) {
    int count;
    u32 code;
    u8 i;
    u8 ch;

    count = 0x15;
    code = telopLineCharCodes[index];
    if (code == 0) {
        do {
            *tiles++ = 0xf;
            count--;
        } while (count > 0);
        return;
    }
    i = 0;
    do {
        ch = telopBox.cellRows[index][i];
        i++;
        *tiles++ = (u16)(code | (ch << 8));
        code = (u16)(code + 1);
        count--;
    } while (count > 0);
}

// Sets the message status: window phase of the message box and the status byte of the message request block
void statusUpdate(MSG_STATUS mode) {
    messageBox.windowPhase = mode;
    messageRequest.phase = messageBox.windowPhase;
}

// The original re-materialises the address of messageBox for every field access, which only a cast expression does
#define MSG_BOX ((KNIFE_MSGSYS *)&messageBox)

// msgWinSizeChange() (0x0204ab20): grows (mode 1) or shrinks (mode -1) the message window by one step and resizes its
// slot (even width and height, centred on the origin); returns 1 when the limit is reached
int msgWinSizeChange(s32 mode) {
    WindowSlot *slot;
    int limit = 0;
    s8 step;

    MSG_BOX->sizeStep = MSG_BOX->sizeStep + (s8)mode;
    if (MSG_BOX->sizeStep <= 0) {
        MSG_BOX->sizeStep = 0;
        limit = 1;
    } else if (MSG_BOX->sizeStep >= 8) {
        MSG_BOX->sizeStep = 8;
        limit = 1;
    }

    slot = &msgWindowSlots[cockpitState.bufferIndex];
    step = MSG_BOX->sizeStep;
    if (step != 0) {
        u32 width = (u32)(step * ((u32)(MSG_BOX->sizeBits << 27) >> 23)) >> 7;
        u8 widthLow;
        u32 height;
        u8 heightLow;

        slot->width = width;
        widthLow = slot->width;
        if (widthLow & 1) {
            slot->width = widthLow + 1;
        }
        slot->tileX = (u8)(((u32)(MSG_BOX->originBits << 27) >> 27) + ((u32)(MSG_BOX->sizeBits << 27) >> 28) -
                           ((u32)slot->width >> 1));
        height = (u32)(step * (((u32)(MSG_BOX->sizeBits << 24) >> 29) << 4)) >> 7;
        slot->height = height;
        heightLow = slot->height;
        if (heightLow & 1) {
            slot->height = heightLow + 1;
        }
        slot->tileY = (u8)(((u32)(MSG_BOX->drawFlags << 27) >> 27) + ((u32)(MSG_BOX->sizeBits << 24) >> 30) -
                           ((u32)slot->height >> 1));
    } else {
        slot->tileY = 0xff;
        slot->tileX = 0xff;
        slot->height = 0xff;
        slot->width = 0xff;
    }
    slot->unk_02 = messageStatics.windowSerial[0];
    slot->active = messageStatics.windowSerial[0];
    return limit;
}

// Draws the frame of the current window slot and copies it into the saved slot
void createWindow(void) {
    u8 slotIndex;
    u16 attr;
    u8 *tiles;
    WindowSlot *slot;

    if (messageBox.sizeStep <= 0) {
        return;
    }
    attr = (u16)((((u32)messageBox.layoutFlags << 24) >> 30) << 12 | 0x88);
    slotIndex = cockpitState.bufferIndex;
    slot = &msgWindowSlots[slotIndex];
    tiles = hudTileMap[slotIndex] + ((slot->tileX + (slot->tileY << 5)) << 1);
    MessageFrameDisp((u16 *)tiles, slot->width, slot->height, attr);
    dispString();
    dispEnqCursor();
    dispCursor();
    slotIndex = cockpitState.bufferIndex;
    slot = &msgWindowSlots[slotIndex];
    {
        WindowSlot *dst = &msgDrawnWindowSlots[slotIndex];
        *dst = *slot;
    }
    CockpitRequestRedraw();
}

// MessageFrameDisp(tiles, width, height, attr) (0x0204ad38): writes a window frame into a 32-column tile map. The top
// row starts at tiles and the bottom row height + 1 rows below; the side columns run between them. attr is the map entry
// of the corner tile, the following entries are the horizontal edge and the side tiles; 0x400 and 0x800 are the flips
void MessageFrameDisp(u16 *tiles, s16 width, s16 height, u16 attr) {
    u16 *top;
    u16 *bottom;
    s16 count;

    top = tiles;
    bottom = tiles + 32 + height * 32;
    *top++ = attr;
    (tiles + height * 32)[32] = attr | 0x800;
    bottom++;
    if (width > 0) {
        *top++ = attr + 1;
        *bottom++ = (attr + 1) | 0x800;
        for (count = width - 2; count-- > 0;) {
            *top++ = attr + 2;
            *bottom++ = (attr + 2) | 0x800;
        }
        *top++ = (attr + 1) | 0x400;
        *bottom++ = (attr + 1) | 0xc00;
    }
    *top = attr | 0x400;
    *bottom = attr | 0xc00;
    if (height <= 0) {
        return;
    }
    tiles[32] = attr + 3;
    top[32] = (attr + 3) | 0x400;
    tiles += 64;
    top += 64;
    for (height -= 2; height-- > 0;) {
        tiles[0] = attr + 4;
        top[0] = (attr + 4) | 0x400;
        tiles += 32;
        top += 32;
    }
    *tiles = (attr + 3) | 0x800;
    *top = (attr + 3) | 0xc00;
}
