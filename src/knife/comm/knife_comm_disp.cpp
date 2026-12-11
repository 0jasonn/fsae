#include "engine/functions.h"
#include "knife/message/knife_message.h"
#include "ui/message.h"
#include "global.h"
#include "types.h"
#include "actor/enemy/knife_msgsys.h"
#include "engine/message_request.h"
#include "knife/comm/knife_comm_skip.h"
#include "engine/frame_counter.h"
#include "knife/app/knife_app.h"

// Knife comm display actor (module knife_comm_disp). Address -> name:
//   0x0204b2f0 knife_commDispInit
//   0x0204b488 isSkipAvailable
//   0x0204b4dc knife_commDispMove
//   0x0204b6f4 knife_commDispWait
//   0x0204b7d8 knife_commDispDie
//   0x0204b7fc knife_commDispLF
//   0x0204b900 knife_commDispRoll
//   0x0204ba1c knife_commDispEnq

extern u8 pauseDialogBuffer[]; // pause dialog buffer

// Initialises the message box: clears the pause dialog buffer, sets up the text renderer canvas (the normal box or the
// closing box, openMode 2), tokenizes the message and starts it at subState 1.
void knife_commDispInit(KNIFE_MSGSYS *msg) {
    WindowSlot *slot;
    u16 frameSize;
    u16 msgId;
    void *app;

    MI_CpuFill8(pauseDialogBuffer, 0, 0x800);
    slot = &data_0216efe0[cockpitState.bufferIndex];
    if (msg->openMode != 2) {
        frameSize = (u16)(messageRequest.width << 3);
        Knife_Message_MessageTextRender_initWithCanvas(msg->renderer, (void *)data_021371a0,
                                                       (void *)(pauseDialogBuffer + ((slot->tileY * 0x20 + 0x22) * 2)), 0x3090,
                                                       0, 0, frameSize, 0x20);
        ((Knife::Message::MessageTextRender *)msg->renderer)->setSceneInfo(msg);
        ((Knife::Message::MessageTextRender *)msg->renderer)->setField35(2);
        ((Knife::Message::MessageTextRender *)msg->renderer)->setField34(0x10);
        msg->renderer->canvasOps->clear(&msg->renderer->canvas, 0xf);
        knife_msgLineChange(msg, 0);
        msgId = messageRequest.msgId;
    } else {
        Knife_Message_MessageTextRender_initWithCanvas(msg->renderer, (void *)0x6014bc0, (void *)((u8 *)pauseDialogBuffer + 0x5c0), 0x305e,
                                                       0, 0, 0xa8, 0x10);
        ((Knife::Message::MessageTextRender *)msg->renderer)->setSceneInfo(msg);
        ((Knife::Message::MessageTextRender *)msg->renderer)->setField35(2);
        msg->renderer->canvasOps->clear(&msg->renderer->canvas, 0xf);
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

extern "C" int isSkipAvailable(KNIFE_MSGSYS *msg);
extern "C" void knife_commDispMove(KNIFE_MSGSYS *msg);

extern u8 localPlayerIndex[];
extern const s8 data_020d7c18[]; // step table of the text speed, indexed by the low nibble of speedSetting

// Knife::Message::Token as the move function calls it: slot 2 gives the number of parts, slot 5 analyzes one part
class MsgToken {
public:
    virtual void dtorSlot(void);
    virtual void deletingDtorSlot(void);
    virtual s32 getCount(void) const;
    virtual void slot3(void);
    virtual void slot4(void);
    virtual void analyze(void *analyzer, s32 index) const;
};

// Token list of the message tokenizer (TextTokenizer: the list at +0x20, its count at +0x24)
typedef struct MsgTokenList {
    u8 unk_00[0x20];
    MsgToken **tokens; // 0x20
    s32 count;         // 0x24
} MsgTokenList;

// Moves the message text. The accumulator moveAccum is reduced by the speed (1, 2 or 5), then the steps of the speed
// setting are added until it is positive; that many steps run, and each analyzes one part of the token list.
void knife_commDispMove(KNIFE_MSGSYS *msg) {
    s16 steps;
    MsgTokenList *tokenList;
    MsgToken *token;
    void *instance;
    u8 playerIndex;
    u8 speed;
    u8 frameState;

    if (msg->unk_dd != 0) {
        msg->unk_dd--;
        return;
    }
    if (msg->unk_de != 0) {
        msg->unk_de--;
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
        msg->moveAccum += data_020d7c18[msg->speedSetting];
    } while (msg->moveAccum <= 0);

    ((Knife::Message::MessageTextRender *)msg->renderer)->clearField36();
    speed = 2;
    do {
        tokenList = (MsgTokenList *)msg->tokenizer;
        if (msg->tokenIndex == tokenList->count) {
            return;
        }
        token = tokenList->tokens[msg->tokenIndex];
        if (token->getCount() != 0) {
            token->analyze(msg->renderer, msg->tokenSub);
            msg->tokenSub = msg->tokenSub + 1;
            if (msg->tokenSub == token->getCount()) {
                msg->tokenSub = 0;
                msg->tokenIndex = msg->tokenIndex + 1;
            }
        } else {
            token->analyze(msg->renderer, 0);
            msg->tokenSub = 0;
            msg->tokenIndex = msg->tokenIndex + 1;
        }
        if (((Knife::Message::MessageTextRender *)msg->renderer)->getField36() == 0) {
            return;
        }
        if (msg->unk_dd != 0 || msg->waitTimer != 0) {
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
        if (msg->unk_d6 != 0) {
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
// change is requested through openMode 2. Otherwise it asks for a line change and moves the scroll bars of data_0217d358.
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
        msg->renderer->canvasOps->clear(&msg->renderer->canvas, 0xf);
        ((Knife::Message::MessageTextRender *)msg->renderer)->setOffset(0, 0);
    } else {
        if (msg->lineQueue[2] == 0) {
            knife_msgLineChange(msg, 2);
        }
        msg->lineChangeReq = 1;
        data_0217d358[8] -= 2;
        data_0217d358[9] -= 2;
        data_0217d358[10] -= 2;
        data_0217d358[11] -= 2;
    }
    Knife_palletChange(msg, msg->palletBits | 0x40);
    msg->subState = 1;
}

extern u8 data_0217d350[];           // saved state, written by the choice dispatch
extern u8 data_0217d358[];           // choice block of the message box, cleared by MemClearFast
extern u8 knifeChoiceMsgIds[];       // message id low byte for each choice state (knifeChoiceMsgIds)
extern u8 *const knifeChoiceRows[];  // rows of direction states for each entry count (knifeChoiceRows)

// Choice block of the message box (data_0217d358): the entry count, the current state, and the entry values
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
    KnifeChoiceBlock *choice = (KnifeChoiceBlock *)data_0217d358;
    void *instance;
    u8 playerIndex;
    u16 keys;
    u8 msgIdLow;
    u16 newMsgId;
    s8 count;
    u16 run;
    u8 first;
    u8 *row;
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
            msg->unk_df = 3;
        }
        data_0217d350[1] = ((KnifeChoiceBlock *)data_0217d358)->state;
        data_0217d350[0] = 3;
        MemClearFast(data_0217d358, 0x14);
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
