// The message box and the telop box (0x02049ea8-0x0204bb9c): requests, the per-frame update, the state handlers
// (init, open, move, close, die), the window drawing and the move functions of the message text (knife_commDisp*).
// A state handler returns 0 when the state is done.

#include "engine/functions.h"
#include "engine/entity.h"
#include "global.h"
#include "ui/message.h"
#include "types.h"
#include "engine/telop_request.h"
#include "knife/message/knife_message.h"
#include "engine/message_request.h"
#include "knife/app/knife_app.h"
#include "game/message.h"
#include "game/cockpit.h"
#include "engine/cockpit_state.h"
#include "ui/msgwin.h"
#include "actor/enemy/knife_msgsys.h"
#include "knife/comm/knife_comm_skip.h"
#include "engine/frame_counter.h"

// The move functions of the message text, in msgMoveTable
void knife_commDispInit(KNIFE_MSGSYS *msg);
void knife_commDispWait(KNIFE_MSGSYS *msg);
void knife_commDispDie(KNIFE_MSGSYS *msg);
void knife_commDispLF(KNIFE_MSGSYS *msg);
void knife_commDispRoll(KNIFE_MSGSYS *msg);
void knife_commDispEnq(KNIFE_MSGSYS *msg);
extern "C" void knife_commDispMove(KNIFE_MSGSYS *msg);
extern "C" int isSkipAvailable(KNIFE_MSGSYS *msg);

// The states of the two boxes
int State_ClearFlagE3(void);
int msgOpen(void);
int msgClose(void);
int msgDie(void);
int Stub_ReturnZero(void);
int Stub_ReturnZero2(void);
int tlpInit(void);
int tlpOpen(void);
int tlpClose(void);
int tlpDie(void);

// Steps of the text speed (speedSetting)
static const s8 textSpeedStepTable[] = {5, 3, 1};

// Rows of the choice blocks with 2, 3 and 4 entries: per run of equal entries and current entry, four 2-bit entry
// numbers for the direction keys
static const u8 knifeChoiceRows2[] = {
    0x40, 0x45,
    0x01, 0x51,
};
static const u8 knifeChoiceRows3[] = {
    0x40, 0x46, 0x86,
    0x81, 0x91, 0x8a,
    0x01, 0x52, 0xa6,
};
static const u8 knifeChoiceRows4[] = {
    0x40, 0x46, 0x87, 0xcb,
    0x81, 0xd1, 0x8b, 0xdb,
    0xc1, 0xd2, 0xe6, 0xcf,
    0x01, 0x52, 0xa7, 0xfb,
};
static const u8 *knifeChoiceRows[] = {NULL, knifeChoiceRows2, knifeChoiceRows3, knifeChoiceRows4};

// The request MessageRequest() starts from
static const MessageRequestWork messageInitData = {1, {2, 3}, 1, 16, 28, 4};

// States of the message box and of the telop box
static MsgStateFunc messageStates[] = {State_ClearFlagE3, msgInit, msgOpen, msgMove, msgClose, msgDie};
static MsgStateFunc telopStates[] = {Stub_ReturnZero, tlpInit, tlpOpen, tlpMove, tlpClose, tlpDie, Stub_ReturnZero2};

// Move functions of the message text (subState)
static MsgMoveFunc msgMoveTable[] = {
    knife_commDispInit, knife_commDispMove, knife_commDispWait, knife_commDispDie,
    knife_commDispLF,   knife_commDispRoll, knife_commDispEnq,
};

// Empty entry of the object dispatch table: this object type has nothing to do.
void Callback_Empty0(void) {
}

// Empty entry of the object dispatch table, like Callback_Empty0.
void Callback_Empty1(void) {
}

// Empty entry of the object dispatch table, like Callback_Empty0.
void Callback_Empty2(void) {
}

// Empty entry of the object dispatch table, like Callback_Empty0.
void Callback_Empty3(void) {
}

// Asks the message box to close: when a message is requested or shown (phase nonzero), sets the close phase 0x87.
void Status_ArmIfEnabled(void) {
    u8 value = messageRequest.phase & 0x7f;
    if (value != 0) {
        messageRequest.phase = 0x87;
    }
}

// Releases a telop that was requested with bit 15 of its id, which keeps other telops out, and lets the box stop
// waiting for the request.
void TelopClose(void) {
    u16 flags = telopRequest.requestId;
    if (flags & 0x8000) {
        telopRequest.requestId = flags & 0x7fff;
    }
    telopBox.noTelopWait = 1;
}

// Asks the message box to show the text msgId.
void MessageRequest(u16 value) {
    MIi_CpuCopy32(&messageInitData, &messageRequest, 0x18);
    messageRequest.msgId = value;
}

// Asks the telop box to show a text, unless one with bit 15 of its id holds it. Outside wireless play eight of the ids
// are replaced by the text 500 above. The hundreds of the id select the window frame.
void TelopRequest(u16 telopId) {
    u16 shiftedIds[] = {1001, 1101, 1201, 1301, 1302, 1303, 1006, 1009};

    u32 i;
    int found = 0;
    u8 bank;

    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        for (i = 0; i < 8; i++) {
            if (telopId == shiftedIds[i]) {
                telopId = (u16)(telopId + 0x1f4);
                found = 1;
                break;
            }
        }
    }
    if (telopRequest.requestId & 0x8000) {
        return;
    }
    MemClearFast(&telopRequest, 0x18);
    telopRequest.active = 1;
    telopRequest.requestId = telopId;
    telopRequest.flags = (telopRequest.flags & ~0xf) | 3;
    telopId &= 0x7fff;
    if (found) {
        telopId = (u16)(telopId - 0x1f4);
    }
    bank = (u8)((s32)(telopId - 1000) / 100);
    telopRequest.flags = (telopRequest.flags & ~0x30) | ((bank & 3) << 4);
}

// Clears the message request, the message box, its window slots and the select state.
void MessageInitialize(void) {
    MemClearFast(&messageRequest, 0x18);
    MemClearFast(&messageBox, 0xe8);
    MemClearFast(msgWindowSlots, 0x10);
    MemClearFast(msgDrawnWindowSlots, 0x10);
    MemClearFast(msgSelectState, 4);
    messageStatics.windowSerial[0] = 0;
}

// Clears the telop request, the telop box and its window slots.
void TelopInitialize(void) {
    MemClearFast(&telopRequest, 0x18);
    MemClearFast(&telopBox, 0xe8);
    MemClearFast(telopWindowSlots, 0x10);
    MemClearFast(telopDrawnWindowSlots, 0x10);
    messageStatics.windowSerial[1] = 0;
}

// Per-frame message update: starts a new box, runs the state tables and draws the windows
void Message(void) {
    u8 mode;
    u32 i;

    if (telopRequest.active == 1) {
        telopRequest.active = 0;
        telopBox.state = 1;
    }

    mode = messageRequest.phase;
    switch (mode) {
    case 1:
        messageBox.lineChangeReq = 0;
        messageBox.state = 1;
        messageStatics.windowSerial[0] = (messageStatics.windowSerial[0] + 1) | 0x80;
        break;
    case 0x87:
        if (messageBox.windowPhase <= 1) {
            messageBox.state = 5;
        } else if (messageBox.windowPhase <= 6) {
            messageBox.state = 4;
        }
        break;
    }

    do {
        i = telopBox.state;
    } while (telopStates[i]() != 0);

    if (messageBox.waitTimer != 0) {
        messageBox.waitTimer--;
    } else if (messageBox.lineChangeReq != 0) {
        messageBox.lineChangeReq = 0;
        knife_msgLineChange(&messageBox, 2);
    } else {
        do {
            i = messageBox.state;
        } while (messageStates[i]() != 0);
    }

    deleteWindow();
    telopWindow();
    createWindow();
}

// Last state of the message box loop: clears its state flag and finishes
int State_ClearFlagE3(void) {
    messageBox.windowMode = 0;
    return 0;
}

// State 0 of the telop box, the idle state: does nothing and returns 0.
int Stub_ReturnZero(void) {
    return 0;
}

// msgInit() (0x0204a258): message box initialization: clears the work blocks, copies the request into the box, sets up
// the window and returns 1 (the message states run next).
int msgInit(void) {
    KNIFE_MSGSYS *msg = &messageBox;
    u32 guardFlags;
    s32 one;

    MemClearFast(msgWindowSlots, 0x10);
    MemClearFast(msgChoiceBlock, 0x14);
    MemClearFast(msg, 0xe8);
    MIi_CpuCopy32(&messageRequest, &msg->windowPhase, 0x18);
    msg->layoutFlags = (msg->layoutFlags & ~0xf) | 1;
    Knife_MsgReadPtrFromID(&msg->datRead, msg->msgId);
    one = 1;
    messageStatics.msgWindowSlots[0].unk_00 = messageStatics.msgWindowSlots[1].unk_00 = messageStatics.windowSerial[0];
    msg->openMode = one;
    msg->state = 2;
    Knife_msgFrameDma(msg, msg->frameBank);
    statusUpdate((MSG_STATUS)one);
    msg->renderer = &KnifeApp_getInstance()->messageRender;
    msg->tokenizer = &KnifeApp_getInstance()->messageTokenizer;
    Knife_palletChange(msg, 0x71);
    guardFlags = messageStatics.msgAppInfoGetterGuard;
    if ((guardFlags & 1) == 0) {
        messageStatics.msgAppInfoGetter.vtbl = appInfoGetterVtable;
        messageStatics.msgAppInfoGetter.msg = NULL;
        messageStatics.msgAppInfoGetter.fallback = 0;
        messageStatics.msgAppInfoGetterGuard = guardFlags | 1;
    }
    msg->appInfo = &msgAppInfoGetter;
    msgAppInfoGetter.msg = msg;
    return one;
}

// Telop box initialization: clears the work blocks and sets up the telop window; returns 0 (the telop states run next)
int tlpInit(void) {
    KNIFE_MSGSYS *telop = &telopBox;
    u32 idMask = 0x7fff;
    u8 initMode = 2;
    u32 flags;

    MemClearFast(telopWindowSlots, 0x10);
    MemClearFast(telop, 0xe8);
    MIi_CpuCopy32(&telopRequest, &telopBox.windowPhase, sizeof(TelopWork));
    telop->layoutFlags = (telop->layoutFlags & ~0xf) | 1;
    telop->msgId &= idMask;
    Knife_MsgReadPtrFromID(&telopBox.datRead, telop->msgId);
    MIi_CpuClearFast(idMask - 0x8000, (u8 *)&msgCharBuffer + 0x1080, 0x500);
    Stub_IgnoreArg(initMode);
    SoundReq(0x79);
    telop->drawFlags = (telop->drawFlags & ~0x1f) | 0x18;
    telop->unk_2a = 0xa0;
    telop->openMode = initMode;
    telop->state = initMode;
    Knife_msgFrameDma(telop, ((u32)telop->layoutFlags << 26) >> 30);
    telop->renderer = &KnifeApp_getInstance()->telopRender;
    telop->tokenizer = &KnifeApp_getInstance()->telopTokenizer;
    Knife_palletChange(telop, 0x71);
    flags = messageStatics.telopAppInfoGetterGuard;
    if ((flags & 1) == 0) {
        messageStatics.telopAppInfoGetter.vtbl = appInfoGetterVtable;
        messageStatics.telopAppInfoGetter.msg = NULL;
        messageStatics.telopAppInfoGetter.fallback = 0;
        messageStatics.telopAppInfoGetterGuard = flags | 1;
    }
    telop->appInfo = &telopAppInfoGetter;
    telopAppInfoGetter.msg = telop;
    return 0;
}

// Message box open state: plays the open sound, sizes the window up and moves to state 3 when done
int msgOpen(void) {
    if (messageBox.windowMode != 1) {
        messageBox.windowMode = 1;
        SoundReq(0x43);
    }
    statusUpdate((MSG_STATUS)2);
    if (msgWinSizeChange(1) != 0) {
        messageBox.state = 3;
    }
    return 0;
}

// Telop box open state: moves to state 3 when the window is open
int tlpOpen(void) {
    if (telopUpdate(-1) != 0) {
        telopBox.state = 3;
    }
    return 0;
}

// Message box close state: clears the line queue, plays the close sound and moves to state 5 when closed
int msgClose(void) {
    if (messageBox.windowMode != 3) {
        messageBox.windowMode = 3;
        messageBox.lineQueue[3] = 0;
        messageBox.lineQueue[2] = 0;
        messageBox.lineQueue[1] = 0;
        messageBox.lineQueue[0] = 0;
        SoundReq(0x44);
    }
    statusUpdate((MSG_STATUS)7);
    if (msgWinSizeChange(-1) != 0) {
        messageBox.state = 5;
    }
    return 0;
}

// Telop box close state: moves to state 5 when the window is closed
int tlpClose(void) {
    if (telopUpdate(1) != 0) {
        telopBox.state = 5;
    }
    return 0;
}

// Message box shutdown: starts the close animation and resets the state
int msgDie(void) {
    statusUpdate((MSG_STATUS)0);
    messageBox.windowMode = 4;
    messageBox.state = 0;
    return 0;
}

// Telop box shutdown: stops the telop window and releases the request
int tlpDie(void) {
    telopUpdate(0);
    telopBox.state = 0;
    telopRequest.active = 0;
    telopBox.windowPhase = 0;
    return 0;
}

// Empty state handler that returns 0
int Stub_ReturnZero2(void) {
    return 0;
}

// Telop box move state: runs the current move on the telop box, then updates the telop window
int tlpMove(void) {
    msgMoveTable[telopBox.subState](&telopBox);
    telopUpdate(0);
    return 0;
}

// Message box move state: opens the move window, runs the current move on the message box, then sizes the window
int msgMove(void) {
    statusUpdate((MSG_STATUS)3);
    messageBox.windowMode = 2;
    msgMoveTable[messageBox.subState](&messageBox);
    msgWinSizeChange(0);
    return 0;
}

// Knife_palletChange(msg, value) (0x0204a69c): sets the palette of the text that is drawn next. When the palette group
// changes, the renderer first moves on to the next cell boundary; the attribute cells from there to the end of the row
// take the new palette bits, in both rows of the text line
void Knife_palletChange(KNIFE_MSGSYS *msg, u8 value) {
    Knife::Message::MessageTextRender *renderer;
    s16 count;
    u8 column;
    u8 *cells;

    if ((msg->palletBits & 0x30) != (value & 0x70)) {
        renderer = msg->renderer;
        msg->palletBits = value & 0x3f;
        if (renderer->offsetX - msg->isCharDrawn > 0) {
            renderer->offsetX = (renderer->offsetX + 7) & 0xf8;
        }
    } else {
        msg->palletBits = value & 0x3f;
    }
    msg->textColor = value & 0xf;
    column = msg->renderer->offsetX / 8;
    count = 0x1e - column;
    if (msg->openMode == 2) {
        cells = &msg->cellRows[0][column];
    } else {
        cells = &msg->cellRows[msg->lineIndex << 1][column];
    }
    if (count < 0) {
        count = 0;
    }
    value &= 0x30;
    while (count-- != 0) {
        cells[0] = cells[0x1e] = value;
        cells++;
    }
}

// Message and telop window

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
    slot = &msgWindowSlots[bank];
    width = slot->width;
    if (width == 0 || (height = slot->height) == 0) {
        return;
    }
    tiles = (u16 *)(hudTileMap[bank] + ((slot->tileX + (slot->tileY << 5) + 1) << 1));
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
    QueueDma(0x06015200, msgCharBuffer, 0xe00);
}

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

    if (msgChoiceBlock[0] < 2) {
        return;
    }
    choice = msgChoiceBlock[3];
    if (msgChoiceRows[choice] > 2) {
        return;
    }
    bank = cockpitState.bufferIndex;
    slot = &msgWindowSlots[bank];
    tiles = (u16 *)hudTileMap[bank] + WindowSlot_getTileIndex(slot);
    pos = msgChoiceColumns[(u8)choice] + (msgChoiceRows[(u8)choice] << 5) + 0x21;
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
    pos = (msgWindowSlots[bank].width - 2) + ((msgWindowSlots[bank].height + 1) << 5);
    tiles = (u16 *)(hudTileMap[bank]);
    tiles += msgWindowSlots[bank].tileX + (msgWindowSlots[bank].tileY << 5);
    u8 *dst = (u8 *)tiles;
    dst += pos << 1;
    *(u16 *)dst = 0x8f;
}

// Does nothing; callers pass a value that is ignored
void Stub_IgnoreArg(int arg) {
}

// Knife_msgFrameDma (0x0204b1b4): uploads the message window frame graphics for the given bank to VRAM. While the
// window is closing (openMode 2) it uploads the narrow frame (0x1ba, 0x1bb) instead of the full one (0x1b6). The
// request byte (bank | 0x80) is remembered in loadedFrameBank so that an unchanged bank is not uploaded again.
void Knife_msgFrameDma(KNIFE_MSGSYS *msg, u32 bank) {
    u32 request = bank | 0x80;
    if (msg->loadedFrameBank == request) {
        return;
    }
    msg->loadedFrameBank = request;
    if (msg->openMode != 2) {
        u8 *frame = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x1b6) + bank * 0x100;
        QueueDma(0x06015100, frame, 0x100);
    } else {
        u8 *frame = KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x1ba);
        QueueDma(0x06014b60, frame, 0x60);
        QueueDma(0x06014b60 - 0x80, KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x1bb) + bank * 0x80, 0x80);
    }
}

// knife_msgLineChange(KNIFE_MSGSYS*, long) (0x0204b250): starts a line change of the message window: sets the line
// change flags, clears the new canvas line, queues the frame color of the two lines (unless the window is closing),
// scrolls the text by one line and refreshes the palette.
void knife_msgLineChange(KNIFE_MSGSYS *msg, s32 lines) {
    u8 frameColor;
    u8 boxWidth;

    if (lines != 0) {
        msg->lineIndex = 1;
        msg->lineState = 1;
    } else {
        msg->lineIndex = 0;
    }
    msg->renderer->clearCanvasLine(msg->lineIndex * 2, 2, 0xf);
    frameColor = msg->lineIndex == 0 ? 0x90 : 0xc8;
    boxWidth = messageRequest.width;
    if (msg->openMode != 2) {
        msg->lineQueue[lines] = frameColor;
        msg->lineQueue[lines + 1] = frameColor + boxWidth;
    }
    msg->renderer->setOffset(0, msg->lineIndex * msg->renderer->lineHeight);
    Knife_palletChange(msg, msg->palletBits | 0x40);
}

// The move functions of the message text (msgMoveTable)

extern u8 pauseDialogBuffer[]; // pause dialog buffer

// Initialises the message box: clears the pause dialog buffer, sets up the text renderer canvas (the normal box or the
// closing box, openMode 2), tokenizes the message and starts it at subState 1.
void knife_commDispInit(KNIFE_MSGSYS *msg) {
    WindowSlot *slot;
    u16 frameSize;
    u16 msgId;
    void *app;

    MI_CpuFill8(pauseDialogBuffer, 0, 0x800);
    slot = &msgWindowSlots[cockpitState.bufferIndex];
    if (msg->openMode != 2) {
        frameSize = (u16)(messageRequest.width << 3);
        Knife_Message_MessageTextRender_initWithCanvas(msg->renderer, (void *)msgCharBuffer,
                                                       (void *)(pauseDialogBuffer + ((slot->tileY * 0x20 + 0x22) * 2)), 0x3090,
                                                       0, 0, frameSize, 0x20);
        msg->renderer->setSceneInfo(msg);
        msg->renderer->setField35(2);
        msg->renderer->setField34(0x10);
        msg->renderer->canvas.operations->clear(&msg->renderer->canvas, 0xf);
        knife_msgLineChange(msg, 0);
        msgId = messageRequest.msgId;
    } else {
        Knife_Message_MessageTextRender_initWithCanvas(msg->renderer, (void *)0x6014bc0, (void *)((u8 *)pauseDialogBuffer + 0x5c0), 0x305e,
                                                       0, 0, 0xa8, 0x10);
        msg->renderer->setSceneInfo(msg);
        msg->renderer->setField35(2);
        msg->renderer->canvas.operations->clear(&msg->renderer->canvas, 0xf);
        Knife_palletChange(msg, 0x71);
        msgId = msg->msgId;
    }
    app = KnifeApp_getInstance();
    msg->tokenizer->tokenize(msgId, (Knife::Message::Language)KnifeApp_getCurrentLanguage(app), (const Knife::Message::IAppInfoGetter *)msg->appInfo);
    msg->tokenIndex = 0;
    msg->tokenSub = 0;
    msg->subState = 1;
}

// 0x0204b488 (original name, plain symbol). Message ids 100-199, 200-299 and 600-699 can be skipped.
int isSkipAvailable(KNIFE_MSGSYS *msg) {
    u16 id = msg->msgId;

    if ((id >= 100 && id <= 199) || (id >= 200 && id <= 299) || (id >= 600 && id <= 699)) {
        return 1;
    }
    return 0;
}

extern u8 localPlayerIndex[];

// Moves the message text. The accumulator moveAccum is reduced by the speed (1, 2 or 5), then the steps of the speed
// setting are added until it is positive; that many steps run, and each analyzes one part of the token list.
void knife_commDispMove(KNIFE_MSGSYS *msg) {
    s16 steps;
    Knife::Message::TextTokenizer *tokenList;
    Knife::Message::Token *token;
    void *instance;
    u8 playerIndex;
    u8 speed;
    u8 frameState;

    if (msg->waitCount != 0) {
        msg->waitCount--;
        return;
    }
    if (msg->voiceTimer != 0) {
        msg->voiceTimer--;
    }
    instance = KnifeApp_getInstance();
    playerIndex = localPlayerIndex[0];
    if (KnifeApp_isWirelessMode(instance) == 0) {
        playerIndex = Knife_Single_SinglePlay_GetInstance()[0];
    }
    if (msg->openMode != 2) {
        speed = 1;
        if ((playerKeys[playerIndex] & 1) != 0) {
            if (isSkipAvailable(msg) != 0) {
                msg->noTelopWait = speed;
                speed = 5;
            }
        }
    } else {
        speed = 2;
        frameState = frameCounter.pauseRequest;
        if ((frameState & 0x80) != 0 && (frameState & 3) == localPlayerIndex[0]) {
            return;
        }
    }
    msg->moveAccum -= speed;
    if (msg->moveAccum > 0) {
        return;
    }
    steps = 0;
    do {
        steps = steps + 1;
        msg->moveAccum += textSpeedStepTable[msg->speedSetting];
    } while (msg->moveAccum <= 0);

    msg->renderer->clearField36();
    speed = 2;
    do {
        tokenList = msg->tokenizer;
        if (msg->tokenIndex == tokenList->tokenCount) {
            return;
        }
        token = tokenList->tokens[msg->tokenIndex];
        if (token->getLength() != 0) {
            token->analyze((Knife::Message::ITokenAnalyzer *)msg->renderer, msg->tokenSub);
            msg->tokenSub = msg->tokenSub + 1;
            if (msg->tokenSub == token->getLength()) {
                msg->tokenSub = 0;
                msg->tokenIndex = msg->tokenIndex + 1;
            }
        } else {
            token->analyze((Knife::Message::ITokenAnalyzer *)msg->renderer, 0);
            msg->tokenSub = 0;
            msg->tokenIndex = msg->tokenIndex + 1;
        }
        if (msg->renderer->getField36() == 0) {
            return;
        }
        if (msg->waitCount != 0 || msg->waitTimer != 0) {
            return;
        }
        if (msg->noTelopWait != 0) {
            steps = speed;
        }
        steps = steps - 1;
    } while (steps > 0);
}

// Waits for the message box to be allowed to move on. While the box is closing (openMode 2) it waits for the frame
// counter flag and the telop request; otherwise it waits for the player's flag in playerKeys. Both paths end by
// setting subState to 3 (the shared block at set_sub3 keeps the code layout of the original).
void knife_commDispWait(KNIFE_MSGSYS *msg) {
    u8 playerIndex;
    u8 state;
    u8 remaining;
    void *instance;

    if (msg->openMode != 2) {
        statusUpdate((MSG_STATUS)6);
        if (msg->waitFlag != 0) {
            return;
        }
        instance = KnifeApp_getInstance();
        playerIndex = localPlayerIndex[0];
        if (KnifeApp_isWirelessMode(instance) == 0) {
            playerIndex = Knife_Single_SinglePlay_GetInstance()[0];
        }
        if ((playerKeys[playerIndex] & 1) != 0) {
            goto set_sub3;
        }
        return;
    }
    state = frameCounter.pauseRequest;
    if ((state & 0x80) != 0 && (state & 3) == localPlayerIndex[0]) {
        return;
    }
    if (msg->noTelopWait == 0) {
        if ((telopRequest.requestId & 0x8000) != 0) {
            msg->stepTimer = 1;
            return;
        }
    } else {
        msg->stepTimer = 0;
    }
    remaining = msg->stepTimer;
    msg->stepTimer = remaining - 1;
    if (remaining != 0) {
        return;
    }
set_sub3:
    msg->subState = 3;
}

// Advances the message to its next state and clears the sub state; a finished message box (openMode 2) also clears unk_e7
void knife_commDispDie(KNIFE_MSGSYS *msg) {
    msg->state++;
    msg->subState = 0;
    if (msg->openMode == 2) {
        msg->noTelopWait = 0;
    }
}

// Line feed of the message: waits for the timer and the key flags, then starts the next line
void knife_commDispLF(KNIFE_MSGSYS *msg) {
    u8 index;
    u8 state;
    void *instance;

    if (msg->openMode == 2) {
        state = frameCounter.pauseRequest;
        if ((state & 0x80) != 0 && (state & 3) == localPlayerIndex[0]) {
            return;
        }
    }
    if (msg->stepTimer != 0) {
        msg->stepTimer--;
        if (msg->stepTimer != 0) {
            return;
        }
        msg->subState = 5;
        msg->lineQueue[2] = 0;
        msg->lineQueue[3] = 0;
        knife_msgLineChange(msg, 0);
        msg->subState = 1;
        return;
    }
    instance = KnifeApp_getInstance();
    index = localPlayerIndex[0];
    if (KnifeApp_isWirelessMode(instance) == 0) {
        index = Knife_Single_SinglePlay_GetInstance()[0];
    }
    if ((playerKeys[index] & 1) == 0) {
        msg->cursorState++;
        return;
    }
    SoundReq(0x42);
    msg->cursorState = 0;
    msg->subState = 5;
    msg->lineQueue[2] = 0;
    msg->lineQueue[3] = 0;
    knife_msgLineChange(msg, 0);
    msg->subState = 1;
    msg->noTelopWait = 0;
}

// Roll: scrolls the text up by one row (the cell rows and the line queue shift; the top row is cleared) when the line
// change is requested through openMode 2. Otherwise it asks for a line change and moves the scroll bars of msgChoiceBlock.
void knife_commDispRoll(KNIFE_MSGSYS *msg) {
    if (msg->openMode == 2) {
        MIi_CpuCopy16(msg->cellRows[1], msg->cellRows[0], 0x1e);
        MIi_CpuCopy16(msg->cellRows[2], msg->cellRows[1], 0x1e);
        MIi_CpuCopy16(msg->cellRows[3], msg->cellRows[2], 0x1e);
        MIi_CpuClear16(0, msg->cellRows[3], 0x1e);
        msg->lineQueue[0] = msg->lineQueue[1];
        msg->lineQueue[1] = msg->lineQueue[2];
        msg->lineQueue[2] = msg->lineQueue[3];
        msg->lineQueue[3] = 0;
        if (msg->lineQueue[0] != 0) {
            return;
        }
        msg->renderer->canvas.operations->clear(&msg->renderer->canvas, 0xf);
        msg->renderer->setOffset(0, 0);
    } else {
        if (msg->lineQueue[2] == 0) {
            knife_msgLineChange(msg, 2);
        }
        msg->lineChangeReq = 1;
        msgChoiceBlock[8] -= 2;
        msgChoiceBlock[9] -= 2;
        msgChoiceBlock[10] -= 2;
        msgChoiceBlock[11] -= 2;
    }
    Knife_palletChange(msg, msg->palletBits | 0x40);
    msg->subState = 1;
}

extern u8 knifeChoiceMsgIds[];       // message id low byte for each choice state (knifeChoiceMsgIds)

// Choice block of the message box (msgChoiceBlock): the entry count, the current state, and the entry values
typedef struct KnifeChoiceBlock {
    u8 unk_00[2];
    s8 count;     // 0x02: number of entries
    s8 state;     // 0x03: current choice, index of knifeChoiceMsgIds
    u8 unk_04[4];
    u8 values[4]; // 0x08: values of the entries, compared to find the run from the first one
} KnifeChoiceBlock;

// Enqueues the choice of the message box: the A or B keys select the message of the current state, the direction keys
// move to the next state of the row table. The block is saved and cleared when the choice is taken.
void knife_commDispEnq(KNIFE_MSGSYS *msg) {
    KnifeChoiceBlock *choice = (KnifeChoiceBlock *)msgChoiceBlock;
    void *instance;
    u8 playerIndex;
    u16 keys;
    u8 msgIdLow;
    u16 newMsgId;
    s8 count;
    u16 run;
    u8 first;
    const u8 *row;
    u8 packed;
    u8 dirKeys;
    u16 bit;
    u8 newState;

    instance = KnifeApp_getInstance();
    playerIndex = localPlayerIndex[0];
    if (KnifeApp_isWirelessMode(instance) == 0) {
        playerIndex = Knife_Single_SinglePlay_GetInstance()[0];
    }
    keys = playerKeys[playerIndex];
    if ((keys & 9) != 0) {
        msgIdLow = knifeChoiceMsgIds[choice->state];
        if (msgIdLow == 0xff) {
            msg->subState = 3;
            msg->stepTimer = 1;
        } else {
            newMsgId = (u16)((msg->msgId & 0xff00) | msgIdLow);
            msg->msgId = newMsgId;
            Knife_MsgReadPtrFromID(&msg->datRead, newMsgId);
            msg->subState = 1;
            msg->lineState = 3;
        }
        msgSelectState[1] = ((KnifeChoiceBlock *)msgChoiceBlock)->state;
        msgSelectState[0] = 3;
        MemClearFast(msgChoiceBlock, 0x14);
        return;
    }

    dirKeys = (keys & 0xf0) >> 4;
    if (dirKeys == 0 || choice->count <= 1) {
        return;
    }
    count = choice->count;
    run = 1;
    if (count > 1) {
        first = choice->values[0];
        do {
            if (choice->values[run] != first) {
                break;
            }
            run = run + 1;
        } while (count > run);
    }
    row = knifeChoiceRows[count - 1] + count * (run - 1);
    packed = row[choice->state];
    bit = 0;
    do {
        if ((dirKeys & 1) != 0) {
            break;
        }
        dirKeys = dirKeys >> 1;
        bit = bit + 2;
    } while (bit < 8);
    newState = (packed >> bit) & 3;
    if (newState == choice->state) {
        return;
    }
    choice->state = newState;
    SoundReq(0x3d);
}
