#include "engine/functions.h"
#include "global.h"
#include "game/pause_req.h"
#include "engine/frame_counter.h"
#include "engine/player.h"
#include "game/scene.h"
#include "engine/misc.h"  // frameCounter.pauseRequest holds the request of the running pause
#include "engine/functions.h" // pause_dialogUpdate returns int (proposed for engine/functions.h)
#include "engine/misc.h"
#include "engine/local_player_index.h"
#include "engine/telop_request.h"
#include "engine/message_request.h"
#include "engine/cockpit_state.h"
#include "engine/palette_buff.h"
#include "game/keyread.h"

// Pause: pause_req, pause_req_wait, pause_dialogDisp, pause_dialogUpdate, pause_start, pause_wait.

// 0x02053ab8 pause_req (original name): requests a pause of the given kind.

void pause_req(u8 kind) {
    frameCounter.pauseRequest = kind | 0x80;
    pauseState.mode = 3;
    pauseState.kind = kind;
    pauseState.count++;
}

// pause_req_wait (0x02053aec): waits for the request delay (pauseState.mode) of a pause request to run out, then starts
// the pause (pause_start) unless the requesting player is holding the pause key or is down (iframes bit 7). Clears the
// pause request when the pause phase is not 2.
void pause_req_wait(void) {
    pauseState.mode--;
    if (pauseState.mode != 0) {
        return;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        u8 requester = pauseState.kind;
        if (!(playerKeysPrev[requester] & 0x1000)) {
            if ((s8)playerWork[requester].entity->iframes >= 0) {
                pause_start(requester);
            }
        }
    } else {
        if (!(playerKeysPrev[0] & 0x1000) || !(playerKeysPrev[1] & 0x1000)) {
            if ((s8)playerWork[0].entity->iframes >= 0 || (s8)playerWork[1].entity->iframes >= 0) {
                pause_start(0);
            }
        }
    }
    if (pauseState.count != 2) {
        frameCounter.pauseRequest = 0;
        pauseState.count = 0;
    }
}

// The callers pass the last two arguments as full words (the definition reads them as bytes).
extern "C" void Knife_Message_selectionDialog_doModal(void *dialog, u16 msgId, s32 a, s32 b, s32 c);

// pause_dialogDisp -> pause_dialogDisp (guess): clears the 0x800 byte buffer pauseDialogBuffer and sets up the
// table at pauseHandlerTable (the same block that Pause reads the handler table from).
void pause_dialogDisp(u32 index, s32 unused, u8 value) {
    MI_CpuFill(pauseDialogBuffer, 0, 0x800);
    *(u16 *)((u8 *)&pauseHandlerTable + 0x30) = 0x3090;
    *(u8 **)((u8 *)&pauseHandlerTable + 0x20) = pauseDialogBuffer;
    *(u8 **)((u8 *)&pauseHandlerTable + 0x54) = (u8 *)KnifeApp_getInstance() + 0x1bc;
    *((u8 *)&pauseHandlerTable + 0x32) = 0x17;
    *(u32 *)((u8 *)&pauseHandlerTable + 0x2c) = 0;
    Knife_Message_selectionDialog_initWithMsgScrn(pauseDialogWindow, pauseDialogRect);
    Knife_Message_selectionDialog_setVisible(pauseDialogWindow, 1);
    Knife_Message_selectionDialog_doModal(pauseDialogWindow, (u16)index, 0, value, 0);
}

// pause_dialogUpdate() (0x02053c6c): clears the rows of both HUD tile pages under the pause window, updates the
// selection dialog and copies its rows from pauseDialogBuffer into the page being drawn. Returns 0 (functions.h
// declares it void; the ROM sets r0 = 0).
int pause_dialogUpdate(void) {
    s32 frameX;
    s32 frameY;
    s32 frameW;
    s32 frameH;
    u16 *bgA;
    u16 *bgB;
    u32 row;
    u32 col;
    Knife_Message_selectionDialog_getFrameSize(pauseDialogWindow, &frameX, &frameY, &frameW, &frameH);
    bgA = (u16 *)(data_021361a0[0] + frameY * 0x40);
    bgB = (u16 *)(data_021361a0[1] + frameY * 0x40);
    for (row = 0; row < (u32)frameH; row++) {
        for (col = 0; col < 0x20; col++) {
            bgA[row * 0x20 + col] = 0;
            bgB[row * 0x20 + col] = 0;
        }
    }
    Knife_Message_selectionDialog_update(pauseDialogWindow);
    Knife_Message_selectionDialog_getFrameSize(pauseDialogWindow, &frameX, &frameY, &frameW, &frameH);
    {
        u16 *src;
        u32 copyRow;
        u32 copyCol;
        u16 *dst;
        src = (u16 *)(pauseDialogBuffer + frameY * 0x40);
        dst = (u16 *)(data_021361a0[cockpitState.bufferIndex] + frameY * 0x40);
        for (copyRow = 0; copyRow < (u32)frameH; copyRow++) {
            for (copyCol = 0; copyCol < 0x20; copyCol++) {
                dst[copyRow * 0x20 + copyCol] = src[copyRow * 0x20 + copyCol];
            }
        }
    }
    return 0;
}

// Body of pause_start, written against a PauseState pointer: the stores go through the pointer and the dialog
// arguments are read back from the global, so mwcc reloads them (as the ROM does) and keeps 0 in a register.
static inline void PauseStart_Open(PauseState *state, u8 index) {
    frameCounter.pauseRequest = index | 0x80;
    state->count++;
    state->mode = 0x1e;
    state->resetFlag = 0;
    state->unk_0a = 0;
    if (index == localPlayerIndex) {
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
            state->textId = 0x7d6;
            state->unk_0a = 0;
            state->unk_0c = 8;
        } else {
            state->textId = 0x9ca;
            state->unk_0a = 0;
            state->unk_0c = 7;
        }
        pause_dialogDisp(pauseState.textId, pauseState.unk_0c, pauseState.unk_0a);
        messageRequest.unk_01[1] = (messageRequest.unk_01[1] & ~0x30) | 0x30;
        messageRequest.unk_01[1] = (messageRequest.unk_01[1] & ~0xc0) | 0x40;
        messageRequest.unk_03 = (messageRequest.unk_03 & ~0x1f) | 7;
        messageRequest.unk_04 = (messageRequest.unk_04 & ~0x1f) | 0xa;
        messageRequest.width = 0x10;
    } else {
        TelopRequest(0x83f7);
        telopRequest.params[0] = (u16)(index + 1);
    }
    keyDisable();
}

// pause_start() (0x02053da0): pauses the game for player index. The pausing player gets the pause window (message
// 0x7d6 in wireless mode, 0x9ca otherwise); the others get telop 0x83f7 naming the player.
void pause_start(u8 index) {
    PauseStart_Open(&pauseState, index);
}

extern u8 data_0212c4b8;
extern u8 data_0212c4d4;
extern u16 data_0212c520;

extern u16 scrollArgs[];
extern u8 objAffineSetAlt[];
extern u8 data_0212c4e4;
extern u16 data_0212c510;
extern Entity *data_0212c534;
extern u16 playerKeysPrev[];
extern u8 plScratchBuffer[];
extern const EntityFunc entityDispatchTable[];

extern const u32 data_021186e4[];

extern const s8 *const data_0211525c[];

extern const VoidFunc rankingStepTable[];

void pause_wait(void) {
    keyDisable();
    if ((frameCounter.pauseRequest & 3) == localPlayerIndex) {
        pause_dialogUpdate();
    }
    if (--pauseState.mode == 0) {
        pauseState.count++;
    }
}
