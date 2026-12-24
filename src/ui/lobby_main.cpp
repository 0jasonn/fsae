#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/com_work.h"
#include "engine/screen_globals.h"
#include "game/eff.h"
#include "knife/message/lobby.h"
#include "knife/subtask/subtask.h"
#include "knife/subtask/subtask_work.h"
#include "knife/subtask/subtask_raster.h"
#include "sdk/mi/mi_memory.h"
#include "ui/dialog_machiuke_api.h"
#include "ui/exchange_savedata_api.h"
#include "ui/groupselectuiview.h"
#include "ui/lobby.h"
#include "ui/modeselui.h"
#include "ui/widget/uiobject.h"

#define LOBBY data_02181860.lobby
#define WORK ((SubtaskStatusWork *)*workPtr)

// without this pragma the link state and the lobby pointer of the loop over the players are loaded in the other order
#pragma opt_dead_assignments off
void subTask_lobby(void) {
    SUBTASK_PLAYER_WORK *status;
    SubtaskStatusDrawArgs args;
    u8 **workPtr = &data_0217d348;

    *(u32 *)(*workPtr + 0x52c) += 1;
    LOBBY->isParent = 0;
    LOBBY->playerCount = 0;
    for (s32 i = 0; i < 4; i++) {
        status = &WORK->status[i];
        GetSubtaskPlayerStatus(i, status);
        if (status->isLocal) {
            LOBBY->isParent = i;
        }
        if (status->linkOk == 0) {
            LOBBY->playerAvailability[i] = 0;
            if (data_0217a23c.linkShown[i + 1] == 0) {
                LOBBY->panelMode[i] = 2;
            }
            data_0217a23c.linkShown[i] = status->linkOk;
        } else {
            LOBBY->playerCount++;
            if (data_0217a23c.linkShown[i] == 0) {
                subtask_redraw_text(i);
            }
            s32 linked = status->linkOk;
            LobbyState *lobby = LOBBY;
            data_0217a23c.linkShown[i] = linked;
            lobby->playerAvailability[i]++;
        }
    }
    subtask_make_lobby_raster();
    lobby_noop();
    dialog_machiuke_joy();
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        if (LOBBY->isParent == 0) {
            for (s32 i = 1; i < 4; i++) {
                SUBTASK_PLAYER_WORK *st = &WORK->status[i];
                u32 word;
                u32 slot;
                if (st->linkOk == 0) {
                    LOBBY->panelMode[i] = 2;
                } else {
                    LOBBY->panelMode[i] = ((u16)(st->floatValue >> 16) >> 11) & 3;
                }
                word = st->floatValue;
                slot = word & 0xf;
                switch ((word >> 12) & 0xf) {
                case 1:
                    if (isSpaceColorSlot(slot)) {
                        lobby_setRecvParam((s8)i, 4, 1);
                        LOBBY->colorOwner[slot] = i;
                    } else {
                        lobby_setRecvParam((s8)i, 4, 2);
                    }
                    break;
                case 2:
                    lobby_setRecvParam((s8)i, 4, 1);
                    LOBBY->colorOwner[slot] = 0;
                    break;
                case 3:
                    LOBBY->confirmed[slot] = 1;
                    break;
                }
            }
            LOBBY->recvBits2 &= 0xe000;
            LOBBY->recvBits2 |= LOBBY->colorOwner[3] << 4 | LOBBY->colorOwner[2] << 2 | LOBBY->colorOwner[1];
            LOBBY->recvBits2 |= LOBBY->confirmed[0] << 6 | LOBBY->confirmed[1] << 7 | LOBBY->confirmed[2] << 8 | LOBBY->confirmed[3] << 9;
            LOBBY->recvBits2 |= LOBBY->unk_a5 << 10;
            LOBBY->recvBits2 |= LOBBY->unk_a6 << 13;
        } else {
            updateRecvChild();
        }
    }
    if (LOBBY->phase == 7) {
        comWork.holdFlag = 0;
    } else {
        comWork.holdFlag = 1;
    }
    switch (LOBBY->phase) {
    case 0: update_recruits_friends(); break;
    case 1: update_color_choice(); break;
    case 2: update_colno_req_wait(); break;
    case 3: update_colcancel_req_wait(); break;
    case 4: update_confirm(); break;
    case 5: update_confirm_wait(); break;
    case 6: lobby_updateNone(); break;
    case 7: update_change_stage(); break;
    case 8: update_change_filesel(); break;
    }
    for (u32 j = 0; j < (u32)LOBBY->objectCount; j++) {
        UIObject_update((UIObject *)(LOBBY->objects + j * 0x58));
    }
    for (u32 j = 0; j < 3; j++) {
        data_0217a23c.panelPos[j].x = *(s32 *)(LOBBY->objects + j * 0x58 + 0x9d0) >> 12;
        data_0217a23c.panelPos[j].y = *(s32 *)(LOBBY->objects + j * 0x58 + 0x9d4) >> 12;
    }
    for (u32 j = 0; j < 4; j++) {
        if (LOBBY->playerFlags[j] != 0) {
            LOBBY->flagTimer[j]++;
            if (LOBBY->flagTimer[j] > 0x18) {
                LOBBY->playerFlags[j] = 0;
                LOBBY->flagTimer[j] = 0;
            }
        }
    }
    MI_CpuFill(&args, 0, sizeof(args));
    args.panelMode[1] = LOBBY->panelMode[1];
    args.panelMode[2] = LOBBY->panelMode[2];
    args.panelMode[3] = LOBBY->panelMode[3];
    args.palette[0] = 5;
    args.xOffset = -data_0217d23c.xBase;
    for (u32 j = 0; j < 4; j++) {
        status = &WORK->status[j];
        LOBBY->palette[j] = linkPalToPanePal((s8)status->flag);
        if (LOBBY->phase == 0) {
            args.palette[j] = 3;
        } else {
            if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) && status->isLocal == 0 && j != LOBBY->colorOwner[status->flag]) {
                args.palette[j] = 3;
            } else {
                args.palette[j] = LOBBY->palette[j];
            }
        }
        if (LOBBY->playerFlags[j] != 0) {
            if (LOBBY->flagTimer[j] % 12 > 6) {
                args.palette[j] = 9;
            }
        }
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        if (isFinishedColorChoiceAllPlayers()) {
            args.playerFlag[0] = 1;
        }
    }
    for (u32 j = 0; j < 4; j++) {
        status = &WORK->status[j];
        if (LOBBY->colorOwner[status->flag] != 0 && j != LOBBY->colorOwner[status->flag]) {
            args.playerColor[j] = 4;
        } else {
            args.playerColor[j] = status->flag;
        }
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
            if (LOBBY->colorOwner[status->flag] != 0) {
                if (j == LOBBY->colorOwner[status->flag]) {
                    args.playerFlag[j] = 1;
                }
            }
        } else {
            if (LOBBY->colorOwner[status->flag] != 0) {
                if (j == LOBBY->colorOwner[status->flag]) {
                    args.playerFlag[j] = 1;
                    args.playerFlag[0] = 1;
                }
            }
        }
    }
    args.mode = *(s32 *)(data_0217c23c + 0xf64);
    if (LOBBY->phase != 8) {
        subtask_draw_status(&args);
    }
    for (s32 i = 0; i < 4; i++) {
        LOBBY->linkOk[i] = WORK->status[i].linkOk;
    }
    dialog_msg_check(LOBBY->playerCount, LOBBY->isParent);
    check_registered_player();
    lobby_selection_dialogUpdate();
    func_020b2614(LOBBY->isParent, (u8 *)&comWork.send);
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) && LOBBY->phase != 7) {
        connectCheck();
    }
    if (LOBBY->unk_9c == 0) {
        return;
    }
    subTaskSendScr(1, NULL, 0, 0);
    subTaskSendScr(2, NULL, 0, 0);
    if (LOBBY->unk_9c & 0x8000) {
        func_020827a8(LOBBY->unk_9c & 0x7fff);
        return;
    }
    Task_Chain(LOBBY->unk_9c & 0xff);
}
#pragma opt_dead_assignments reset
