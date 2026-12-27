#include "engine/functions.h"
#include "ui/message.h"
#include "ui/message.h"
#include "knife/app/knife_app.h"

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
