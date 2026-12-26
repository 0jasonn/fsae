#include "engine/functions.h"
#include "ui/message.h"
#include "ui/message.h"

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
    msgWindowSerial[0x24] = msgWindowSerial[0x2c] = msgWindowSerial[0];
    msg->openMode = one;
    msg->state = 2;
    Knife_msgFrameDma(msg, msg->frameBank);
    statusUpdate((MSG_STATUS)one);
    msg->renderer = (Knife::Message::MessageTextRender *)((u8 *)KnifeApp_getInstance() + 0x108);
    msg->tokenizer = (Knife::Message::TextTokenizer *)((u8 *)KnifeApp_getInstance() + 0x44);
    Knife_palletChange(msg, 0x71);
    guardFlags = *(u32 *)(msgWindowSerial + 4);
    if ((guardFlags & 1) == 0) {
        *(u8 **)(msgWindowSerial + 0xc) = appInfoGetterVtable;
        *(u32 *)(msgWindowSerial + 0x10) = 0;
        *(u32 *)(msgWindowSerial + 0x14) = 0;
        *(u32 *)(msgWindowSerial + 4) = guardFlags | 1;
    }
    msg->appInfo = msgAppInfoGetter;
    *(KNIFE_MSGSYS **)(msgAppInfoGetter + 4) = msg;
    return one;
}
