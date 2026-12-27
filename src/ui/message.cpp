// The message box and the telop box: requests, the per-frame update and the state handlers (init, open, move, close,
// die). A handler returns 0 when the state is done.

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

extern const u8 messageInitData[];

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
    MIi_CpuCopy32(messageInitData, &messageRequest, 0x18);
    messageRequest.msgId = value;
}

typedef struct { u16 ids[8]; } TelopIdList;
extern const TelopIdList telopIdList = { { 1001, 1101, 1201, 1301, 1302, 1303, 1006, 1009 } };

// Asks the telop box to show a text, unless one with bit 15 of its id holds it. Outside wireless play eight of the ids
// are replaced by the text 500 above. The hundreds of the id select the window frame.
void TelopRequest(u16 telopId) {
    TelopIdList list = telopIdList;

    u32 i;
    int found = 0;
    u8 bank;

    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
        for (i = 0; i < 8; i++) {
            if (telopId == list.ids[i]) {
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
    ((MsgMoveFunc)msgMoveTable[telopBox.subState])(&telopBox);
    telopUpdate(0);
    return 0;
}

// Message box move state: opens the move window, runs the current move on the message box, then sizes the window
int msgMove(void) {
    statusUpdate((MSG_STATUS)3);
    messageBox.windowMode = 2;
    ((MsgMoveFunc)msgMoveTable[messageBox.subState])(&messageBox);
    msgWinSizeChange(0);
    return 0;
}
