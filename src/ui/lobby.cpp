// The lobby (0x020b11dc-0x020b4e60): the subtask on the lower screen where players join, choose and confirm their colours,
// with the player panels (subtask_draw_status) and the selection dialog. The variables of the lobby are defined at the end.

#include "engine/functions.h"
#include "global.h"
#include "ui/groupselectuiview.h"
#include "knife/subtask/subtask_work.h"
#include "sdk/gx/vram_group.h"
#include "knife/subtask/subtask_bg_offset.h"
#include "game/eff.h"
#include "ui/lobby.h"
#include "engine/screen_globals.h"
#include "ui/widget/uiobject.h"
#include "ui/view_motion.h"
#include "knife/comm/wireless_manager.h"
#include "game/bg_info.h"
#include "knife/subtask/subtask_init.h"
#include "ui/setuptext.h"
#include "knife/message/gamestart.h"
#include "knife/app/knife_app.h"
#include "engine/radar_init.h"
#include "engine/com_work.h"
#include "types.h"
#include "knife/subtask/subtask.h"
#include "ui/link_palette.h"
#include "knife/message/lobby.h"
#include "knife/subtask/subtask_raster.h"
#include "sdk/mi/mi_memory.h"
#include "ui/dialog_machiuke_api.h"
#include "ui/exchange_savedata_api.h"
#include "ui/modeselui.h"
#include "knife/message/selectiondialog.h"
#include "engine/subtask_status.h"
#include "ui/lobby_color_api.h"
#include "engine/player.h"
#include "ui/stagesel_common.h"
#include "ui/oam_entry.h"
#include "knife/comm/comm.h"
#include "game/keyread.h"
#include "knife/subtask/subtask_dialog.h"
#include "knife/message/addoam.h"
#include "game/setbg.h"
#include "sdk/os/dc_cache.h"
#include "sdk/gx/g2.h"
#include "ui/widget/pane.h"
#include "game/scene.h"
#include "knife/comm/msgscrn.h"
#include "knife/message/wstr.h"
#include "knife/subtask/subtask_push_oam.h"
#include "engine/res_player_api.h"

// linkPalToPanePal(signed char) (0x020b11dc): entry of the palette link table
s8 linkPalToPanePal(s8 index) {
    LinkPalTable table;

    table = linkPalTable;
    return table.entry[index];
}

static s32 subtaskPanelRowSpacing = 4; // vertical spacing of the player panels in cells

static inline u32 PackOfs(s32 x, s32 y) {
    return (u32)(((x << 0) & 0x01ff) | ((y << 16) & 0x01ff0000));
}

// Sets up the sub screen for the lobby: clears the work counters, scrolls BG1 and BG2, assigns VRAM banks and
// configures the four backgrounds.
void subTask_lobby_init_vram(void) {
    SubtaskPushStartWork **work = (SubtaskPushStartWork **)&subTaskWork;
    s32 zero = 0;
    s32 *px;
    s32 *py;

    (*work)->frameCount = zero;
    (*work)->blinkCount = zero;
    subTaskSetBG0Offset_reset();
    px = &screenResources.panelPos[1].x;
    py = &screenResources.panelPos[1].y;
    *py = zero;
    *px = zero - 0x100;
    *(volatile u32 *)0x04001014 = PackOfs(*px, *py);
    px = &screenResources.panelPos[2].x;
    py = &screenResources.panelPos[2].y;
    *px = zero - 0x100;
    *py = zero;
    *(volatile u32 *)0x04001018 = PackOfs(*px, *py);
    GXS_SetGraphicsMode(zero);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubBGExtPltt(0x80);
    *(volatile u16 *)0x0400100e = (*(volatile u16 *)0x0400100e & 0x43) | 0x1090;
    *(volatile u16 *)0x0400100c = (*(volatile u16 *)0x0400100c & 0x43) | 0x5100;
    *(volatile u16 *)0x0400100a = (*(volatile u16 *)0x0400100a & 0x43) | 0x5300;
    *(volatile u16 *)0x04001008 = (*(volatile u16 *)0x04001008 & 0x43) | 0x150c;
    *(volatile u16 *)0x04001008 = *(volatile u16 *)0x04001008 & ~3;
    *(volatile u16 *)0x0400100a = (*(volatile u16 *)0x0400100a & ~3) | 1;
    *(volatile u16 *)0x0400100c = (*(volatile u16 *)0x0400100c & ~3) | 2;
    *(volatile u16 *)0x0400100e = (*(volatile u16 *)0x0400100e & ~3) | 3;
    screenFlags.blendPlane1 = 4;
    screenFlags.blendPlane2 = 0x3e;
    screenFlags.blendEv1 = 0xa;
    screenFlags.blendEv2 = 6;
}

// Message id of the title dialog of the lobby
#define LOBBY_MSG (lobbyState->messageId)

// The address of subTaskWork, converted from another pointer type: some functions load it later without the conversion
#define SUBTASK_WORK ((SubtaskStatusWork **)(void *)&subTaskWork)

#define LOBBY_OBJECTS (lobbyState->objects)

// subTask_lobby_init() (0x020b1378): sets up the lobby screen: clears and allocates the lobby block, initialises the
// 0x20 UI objects, loads the backgrounds and cell animations and places the objects at their start positions
void subTask_lobby_init(void) {
    u32 i;
    u32 j;
    s32 zero;
    s32 slotCount;
    UIObject *object;
    OBJInfo *source;
    s32 k;
    s32 language;
    u32 scrIndex;

    SubtaskStatusWork **work = SUBTASK_WORK;
    (*work)->indicatorCountdown = 0;
    (*work)->indicatorCountdownAlt = 0;
    i = 0;
    lobbyState = &lobbyStateStorage;
    MI_CpuFill(&lobbyStateStorage, 0, sizeof(LobbyState));
    zero = 0;
    lobbyState->phase = i;
    lobbyState->objectCount = 0x20;
    lobbyState->objects = (UIObject *)GlobalAlloc((s8)lobbyState->objectCount * sizeof(UIObject));
    lobbyState->bg1ScreenBuffer = EL_GetGlobalAdr(0x600, 0x20);
    lobbyState->bg2ScreenBuffer = EL_GetGlobalAdr(0x600, 0x20);
    lobbyState->dialogCharBuffer = EL_GetGlobalAdr(0x5000, 0x20);
    MIi_CpuClearFast(0, pauseDialogBuffer, 0x600);
    Knife_Message_selectionDialog_clear(&pauseDialogWindow);
    for (i = 0; i < 4; i++) {
        lobbyState->palette[i] = 3;
    }
    for (j = 0; j < (s8)lobbyState->objectCount; j++) {
        UIObject_init(&lobbyState->objects[j], (u8)j);
    }
    subTask_lobby_init_vram();
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        screenResources.gameStartChoice = zero;
        subtaskPanelRowSpacing = 4;
    } else {
        screenResources.gameStartChoice = 2;
        lobbyState->phase = 1;
        lobbyState->panelMode[1] = 1;
        lobbyState->panelMode[2] = 2;
        lobbyState->panelMode[3] = 2;
        subtaskPanelRowSpacing = 6;
    }
    screenResources.unk_2f6c = zero;
    screenResources.unk_2f70 = zero;
    screenResources.gameStartScrollY = 0x40;
    subTask_init_bg2(0x12, 0x13, -1);
    scrIndex = KnifeApp_isWirelessMode(KnifeApp_getInstance()) ? 0x14 : 0x2e;
    subTask_init_bg2_lang(0, 0x2000);
    initScrWithLoad(&screenResources.bg[2].info, 2, scrIndex);
    initScrWithLoad(&screenResources.bg[1].info, 1, 0x15);
    subTask_init_obj(0x17, 0x1a, 0x1b, 0x1c);
    subTask_init_obj_lang(1, 0x2000);
    {
        // resource id and scale of the 0x20 objects: a negative id is a text object, bit 7 takes the cells of
        // screenObjInfo
        LobbyCellEntry cells[0x20] = {
            {0, 0}, {1, 0}, {2, 0}, {3, 0},
            {5, 0}, {6, 0}, {4, 0}, {4, 0},
            {4, 0}, {4, 0}, {7, 0}, {7, 0},
            {7, 0}, {7, 0}, {13, 0}, {14, 0},
            {15, 0}, {16, 0}, {0x80, 0x1000}, {0x81, 0x1000},
            {0x82, 0x1000}, {0x83, 0x1000}, {0x84, 0x1000}, {17, 0},
            {18, 0}, {19, 0}, {20, 0}, {21, 0x1000},
            {-1, -2}, {-3, -4}, {0, 0}, {0, 0},
        };
        initCellAnimation(&lobbyState->objInfo, 0x18, 0x19);
        for (slotCount = 0; slotCount < 0x20; slotCount++) {
            object = &lobbyState->objects[slotCount];
            if (cells[slotCount].id < 0) {
                object->unk_02 = (u8)(-1 - cells[slotCount].id) + 1;
            } else {
                if (cells[slotCount].id & 0x80) {
                    object->cellResourceId = cells[slotCount].id & 0x7f;
                    source = &screenObjInfo;
                } else {
                    object->cellResourceId = cells[slotCount].id;
                    source = &lobbyState->objInfo;
                }
                object->scale = cells[slotCount].scale;
                object->cellPlayer = subTask_GetNewCellAnimation(&object->cellIndex);
                NNS_G2dInitCellAnimation(object->cellPlayer, NNS_G2dGetAnimSequenceByIdx(source->animBank, object->cellResourceId),
                                source->cellBank);
            }
        }
    }
    for (k = 0; k < 4; k++) {
        subtask_setFlag(k, (s8)k);
        screenResources.slots[k].x = 0x2c000;
    }
    i = 0;
    LOBBY_OBJECTS[29].durationFP = i;
    LOBBY_OBJECTS[29].pos.x = i - 0x100000;
    LOBBY_OBJECTS[29].pos.y = i;
    LOBBY_OBJECTS[30].durationFP = i;
    LOBBY_OBJECTS[30].pos.x = i - 0x100000;
    LOBBY_OBJECTS[30].pos.y = i;
    for (u32 n = 0; n < 3; n++) {
        screenResources.panelPos[n].x = LOBBY_OBJECTS[28 + n].pos.x >> 12;
        screenResources.panelPos[n].y = LOBBY_OBJECTS[28 + n].pos.y >> 12;
    }
    language = KnifeApp_getCurrentLanguage(KnifeApp_getInstance());
    lobbyTextSceneInfo.objBuffers[1] = screenResources.bg[1].info.scrChunk->rawData;
    Knife::Message::SetupTextRenderer(&lobbyTextSceneInfo,
                                      (Knife::Message::Language)language, 0);
    Knife_Message_setPendingPtr(0xde);
    {
        KnifeApp *app = KnifeApp_getInstance();
        app->wirelessIcon.x = 0;
        app->wirelessIcon.y = 0;
    }
    *(u32 *)0x04001000 = (*(u32 *)0x04001000 & ~0x1f00) | 0x1f00;
    comWork.send.stageFlag = 0;
    LOBBY_OBJECTS[0].durationFP = 0;
    LOBBY_OBJECTS[0].pos.x = 0x100000;
    LOBBY_OBJECTS[0].pos.y = sTopPanelHiddenY << 12;
    LOBBY_OBJECTS[1].durationFP = 0;
    LOBBY_OBJECTS[1].pos.x = 0x100000;
    LOBBY_OBJECTS[1].pos.y = sTopPanelHiddenY << 12;
    LOBBY_OBJECTS[4].durationFP = 0;
    LOBBY_OBJECTS[4].pos.x = 0x18000;
    LOBBY_OBJECTS[4].pos.y = (sListPanelHiddenY + 0xb4) << 12;
    LOBBY_OBJECTS[3].durationFP = 0;
    LOBBY_OBJECTS[3].pos.x = 0x100000;
    LOBBY_OBJECTS[3].pos.y = (sListPanelHiddenY + 0xc0) << 12;
    LOBBY_OBJECTS[2].durationFP = 0;
    LOBBY_OBJECTS[2].pos.x = 0x100000;
    LOBBY_OBJECTS[2].pos.y = (sListPanelHiddenY + 0xc0) << 12;
    LOBBY_OBJECTS[5].durationFP = 0;
    LOBBY_OBJECTS[5].pos.x = 0x80000;
    LOBBY_OBJECTS[5].pos.y = 0x60000;
    object = &LOBBY_OBJECTS[5];
    object->blinking = 1;
    object->frameCounter = 0;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        if (((const Knife::Comm::WirelessManager *)Knife_Comm_WirelessManager_getInstance())->getState() == 8) {
            lobbyState->isHost = 1;
        }
    }
    subTaskSendStopScr(1);
    subTaskSendStopScr(2);
    subtask_draw_status_clear();
}

// subTask_lobby_end() (0x020b1920): ends the lobby subtask. Deletes the title dialog, frees the four lobby blocks and
// the object info blocks, stops the room and the fade, and clears the wireless flag of the exchange state when the
// device is in wireless mode
void subTask_lobby_end(void) {
    u32 slot;

    knife_title_dialogDelete();
    GlobalFree(lobbyState->objects);
    GlobalFree(lobbyState->bg1ScreenBuffer);
    GlobalFree(lobbyState->bg2ScreenBuffer);
    GlobalFree(lobbyState->dialogCharBuffer);
    for (slot = 0; slot < 4; slot++) {
        subTask_free_slot(slot);
    }
    subTask_free_objinfo(&screenObjInfo);
    subTask_free_objinfo(&lobbyState->objInfo);
    ClearCellDrawn();
    Knife_Message_CleanupTextRenderer();
    if (lobbyState->phase != 8 && lobbyState->phase != 7) {
        eff_fade_out_init(0x1000);
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        comWork.holdFlag = 0;
    }
}
#undef LOBBY_OBJECTS

#define WORK ((SubtaskStatusWork *)*workPtr)

// without this pragma the link state and the lobby pointer of the loop over the players are loaded in the other order
#pragma opt_dead_assignments off
void subTask_lobby(void) {
    SUBTASK_PLAYER_WORK *status;
    SubtaskStatusDrawArgs args;
    SubtaskStatusWork **workPtr = &subTaskWork;

    (*workPtr)->frameCount += 1;
    lobbyState->localPlayerIndex = 0;
    lobbyState->playerCount = 0;
    for (s32 i = 0; i < 4; i++) {
        status = &WORK->status[i];
        GetSubtaskPlayerStatus(i, status);
        if (status->isLocal) {
            lobbyState->localPlayerIndex = i;
        }
        if (status->linkOk == 0) {
            lobbyState->playerAvailability[i] = 0;
            if (screenResources.linkShown[i + 1] == 0) {
                lobbyState->panelMode[i] = 2;
            }
            screenResources.linkShown[i] = status->linkOk;
        } else {
            lobbyState->playerCount++;
            if (screenResources.linkShown[i] == 0) {
                subtask_redraw_text(i);
            }
            s32 linked = status->linkOk;
            LobbyState *lobby = lobbyState;
            screenResources.linkShown[i] = linked;
            lobby->playerAvailability[i]++;
        }
    }
    subtask_make_lobby_raster();
    lobby_noop();
    dialog_machiuke_joy();
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        if (lobbyState->localPlayerIndex == 0) {
            for (s32 i = 1; i < 4; i++) {
                SUBTASK_PLAYER_WORK *st = &WORK->status[i];
                u32 word;
                u32 slot;
                if (st->linkOk == 0) {
                    lobbyState->panelMode[i] = 2;
                } else {
                    lobbyState->panelMode[i] = ((u16)(st->floatValue >> 16) >> 11) & 3;
                }
                word = st->floatValue;
                slot = word & 0xf;
                switch ((word >> 12) & 0xf) {
                case 1:
                    if (isSpaceColorSlot(slot)) {
                        lobby_setRecvParam((s8)i, 4, 1);
                        lobbyState->colorOwner[slot] = i;
                    } else {
                        lobby_setRecvParam((s8)i, 4, 2);
                    }
                    break;
                case 2:
                    lobby_setRecvParam((s8)i, 4, 1);
                    lobbyState->colorOwner[slot] = 0;
                    break;
                case 3:
                    lobbyState->confirmed[slot] = 1;
                    break;
                }
            }
            lobbyState->recvBits2 &= 0xe000;
            lobbyState->recvBits2 |= lobbyState->colorOwner[3] << 4 | lobbyState->colorOwner[2] << 2 | lobbyState->colorOwner[1];
            lobbyState->recvBits2 |= lobbyState->confirmed[0] << 6 | lobbyState->confirmed[1] << 7 | lobbyState->confirmed[2] << 8 | lobbyState->confirmed[3] << 9;
            lobbyState->recvBits2 |= lobbyState->isQuitConfirm << 10;
            lobbyState->recvBits2 |= lobbyState->isStartRequested << 13;
        } else {
            updateRecvChild();
        }
    }
    if (lobbyState->phase == 7) {
        comWork.holdFlag = 0;
    } else {
        comWork.holdFlag = 1;
    }
    switch (lobbyState->phase) {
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
    for (u32 j = 0; j < (u32)lobbyState->objectCount; j++) {
        UIObject_update(&lobbyState->objects[j]);
    }
    for (u32 j = 0; j < 3; j++) {
        screenResources.panelPos[j].x = lobbyState->objects[j + 28].pos.x >> 12;
        screenResources.panelPos[j].y = lobbyState->objects[j + 28].pos.y >> 12;
    }
    for (u32 j = 0; j < 4; j++) {
        if (lobbyState->playerFlags[j] != 0) {
            lobbyState->flagTimer[j]++;
            if (lobbyState->flagTimer[j] > 0x18) {
                lobbyState->playerFlags[j] = 0;
                lobbyState->flagTimer[j] = 0;
            }
        }
    }
    MI_CpuFill(&args, 0, sizeof(args));
    args.panelMode[1] = lobbyState->panelMode[1];
    args.panelMode[2] = lobbyState->panelMode[2];
    args.panelMode[3] = lobbyState->panelMode[3];
    args.palette[0] = 5;
    args.xOffset = -screenFlags.xBase;
    for (u32 j = 0; j < 4; j++) {
        status = &WORK->status[j];
        lobbyState->palette[j] = linkPalToPanePal((s8)status->playerColor);
        if (lobbyState->phase == 0) {
            args.palette[j] = 3;
        } else {
            if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) && status->isLocal == 0 && j != lobbyState->colorOwner[status->playerColor]) {
                args.palette[j] = 3;
            } else {
                args.palette[j] = lobbyState->palette[j];
            }
        }
        if (lobbyState->playerFlags[j] != 0) {
            if (lobbyState->flagTimer[j] % 12 > 6) {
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
        if (lobbyState->colorOwner[status->playerColor] != 0 && j != lobbyState->colorOwner[status->playerColor]) {
            args.playerColor[j] = 4;
        } else {
            args.playerColor[j] = status->playerColor;
        }
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
            if (lobbyState->colorOwner[status->playerColor] != 0) {
                if (j == lobbyState->colorOwner[status->playerColor]) {
                    args.playerFlag[j] = 1;
                }
            }
        } else {
            if (lobbyState->colorOwner[status->playerColor] != 0) {
                if (j == lobbyState->colorOwner[status->playerColor]) {
                    args.playerFlag[j] = 1;
                    args.playerFlag[0] = 1;
                }
            }
        }
    }
    args.mode = screenResources.gameStartChoice;
    if (lobbyState->phase != 8) {
        subtask_draw_status(&args);
    }
    for (s32 i = 0; i < 4; i++) {
        lobbyState->linkOk[i] = WORK->status[i].linkOk;
    }
    dialog_msg_check(lobbyState->playerCount, lobbyState->localPlayerIndex);
    check_registered_player();
    lobby_selection_dialogUpdate();
    lobby_latchRecvBits(lobbyState->localPlayerIndex, (u8 *)&comWork.send);
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) && lobbyState->phase != 7) {
        connectCheck();
    }
    if (lobbyState->taskRequest == 0) {
        return;
    }
    subTaskSendScr(1, NULL, 0, 0);
    subTaskSendScr(2, NULL, 0, 0);
    if (lobbyState->taskRequest & 0x8000) {
        ChangeSubTask(lobbyState->taskRequest & 0x7fff);
        return;
    }
    Task_Chain(lobbyState->taskRequest & 0xff);
}
#pragma opt_dead_assignments reset
#undef WORK

// connectCheck() (0x020b2190): watches the wireless link during the lobby. A parent that lost its children (or that has fewer
// than the game needs) ends the group; when the state of the link does not fit the phase (parent not in state 8, child not
// in state 11) the lobby is left: phase 8, the dialog is removed and the error flags (screenFlags +0xd0 to +0xd2) are set
void connectCheck(void) {
    BOOL one = TRUE;
    void *manager = Knife_Comm_WirelessManager_getInstance();
    s32 state;
    BOOL parentLost;
    BOOL childLost;
    LobbyState *lobby;

    state = ((Knife::Comm::WirelessManager *)(manager))->getState();
    parentLost = FALSE;
    childLost = FALSE;
    lobby = lobbyState;
    if ((u8)(s8)(lobby->phase - 4) <= 2 && lobby->isHost != 0) {
        if ((s8)lobby->playerCount == 1 || gameState.playerCount > Knife_Comm_WirelessManager_getLinkLevel(manager)) {
            parentLost = TRUE;
            Knife_Comm_WirelessManager_endParent(manager);
        }
    }
    if (lobbyState->phase != 8) {
        if (lobbyState->isHost != 0) {
            if (state != 8) {
                parentLost = TRUE;
            }
        } else if (state != 0xb) {
            childLost = TRUE;
        }
    }
    if (parentLost) {
        MachiukeStop();
        lobbyState->timer = 2;
        lobbyState->phase = 8;
        screenFlags.lobbyResult = one;
        screenFlags.lobbyNextScreen = 3;
        screenFlags.lobbyError = -1;
        subtask_dialogDelete();
        if (Knife_Message_selectionDialog_isModal(&pauseDialogWindow)) {
            Knife_Message_selectionDialog_stop(&pauseDialogWindow);
            subTaskSendScr(0, pauseDialogBuffer, 0, 0x400);
        }
        SoundReq(0x40);
    }
    if (childLost) {
        MachiukeStop();
        lobbyState->timer = 2;
        lobbyState->phase = 8;
        lobbyState->isLinkLost = one;
        screenFlags.lobbyResult = 2;
        screenFlags.lobbyNextScreen = 3;
        screenFlags.lobbyError = -1;
        subtask_dialogDelete();
        if (Knife_Message_selectionDialog_isModal(&pauseDialogWindow)) {
            Knife_Message_selectionDialog_stop(&pauseDialogWindow);
            subTaskSendScr(0, pauseDialogBuffer, 0, 0x400);
        }
        SoundReq(0x40);
    }
}

// lobby_setRecvParam(index, flag, value) (0x020b235c, provisional name): ORs the nibble of a player into the receive
// word of the lobby. The nibble is flag << 2 | (value & 3), shifted to the position of the player index
void lobby_setRecvParam(s32 index, s32 flag, s32 value) {
    U32Table4 shift;
    LobbyState *lobby;

    shift = lobbySendNibbleShift;
    lobby = lobbyState;
    lobby->recvBits |= (flag | (value & 3)) << shift.v[index];
}

// getReciveParam(signed char) (0x020b23b8): the nibble of a player in the received parameter word
s32 getReciveParam(s32 index) {
    U32Table4 shift;

    shift = lobbyRecvNibbleShift;
    return (screenFlags.work->status[0].floatValue >> shift.v[index]) & 0xf;
}

static inline u16 recvWord(SubtaskStatusWork **w, int i) { return (u16)((*w)->status[i].floatValue >> 16); }
// On a child, takes the panel modes, the owners of the colour slots, the confirmations and two lobby flags from the
// upper half of the word that the parent sends for each player. Returns s32 but has no return statement, which keeps r0
// free in its loops.
s32 updateRecvChild(void) {
    S32Table4 slotShift = lobbyColorOwnerShift;
    u32 i;
    LobbyState *lobby = lobbyState;
    SubtaskStatusWork **work;
    U32Table4 confirmShift = lobbyConfirmShift;
    u32 k;
    s8 confirmed;
    u32 j;

    i = 1;
    if (i < lobby->playerCount) {
        work = &subTaskWork;
        do {
            lobby->panelMode[i] = (recvWord(work, i) >> 11) & 3;
            lobby = lobbyState;
            i++;
        } while (i < lobby->playerCount);
    }
    SubtaskStatusWork **workAll = &subTaskWork;
    for (j = 1; j < 4; j++) {
        lobbyState->colorOwner[j] =
            (recvWord(workAll, 0) >> slotShift.v[j]) & 3;
    }
    for (k = 0; k < 4; k++) {
        confirmed = (recvWord(workAll, 0) >> confirmShift.v[k]) & 1;
        if (confirmed != 0) {
            lobbyState->confirmed[k] = confirmed;
        }
    }
    u16 word = recvWord(workAll, 0);
    lobbyState->isQuitConfirm = (word >> 10) & 1;
    lobbyState->isStartRequested = (word >> 13) & 1;
}

// Lobby colour state (bss): the pointer at +4 leads to one signed byte per player (0 is free, 1 to 3 are the colours
// taken), the number of players is the byte at +0x3b of that block

// isSpaceColorSlot(long) (0x020b2560): TRUE when the colour slot is still free
BOOL isSpaceColorSlot(s32 slot) {
    s8 *colors;

    colors = (s8 *)lobbyState;
    if (colors[slot] == 0) {
        return TRUE;
    }
    return FALSE;
}

// isFinishedColorChoiceAllPlayers() (0x020b2580): TRUE when every player has picked a colour
BOOL isFinishedColorChoiceAllPlayers(void) {
    s32 taken;
    u32 i;
    s8 *colors;

    colors = (s8 *)lobbyState;
    taken = 1;
    i = 1;
    while (i < 4) {
        if (colors[i] != 0) {
            taken++;
        }
        i++;
    }
    if (taken == colors[0x3b]) {
        return TRUE;
    }
    return FALSE;
}

static inline s32 playerCount(const LobbyState *lobby) { return (s8)lobby->playerCount; }
// TRUE when there are at least two players and every one of them has confirmed a colour.
BOOL isFinishedColorConfirmAllPlayers(void) {
    u32 i;
    LobbyState *lobby = lobbyState;
    if (playerCount(lobby) < 2) return FALSE;
    for (i = 0; i < (u32)playerCount(lobby); i++) {
        if (lobby->confirmed[i] == 0) return FALSE;
    }
    return TRUE;
}

// Latch received lobby bits before clearing both words for the next update.
void lobby_latchRecvBits(s32 playerIndex, u8 *out) {
    LobbyState *lobby;
    s8 phaseIndex;
    u32 latched;

    lobby = lobbyState;
    phaseIndex = lobby->phase - 1;
    if ((u8)phaseIndex <= 1) {
        lobbyState->recvBits2 |= 0x800;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
        lobby = lobbyState;
        latched = lobby->recvBits | ((u32)lobby->recvBits2 << 16);
        ((ComPacket *)out)->stageFlag = latched;
    } else {
        SubtaskStatusWork **outputSlots = SUBTASK_WORK;
        lobby = lobbyState;
        *(u32 *)&(*outputSlots)->status[0].floatValue = lobby->recvBits | ((u32)lobby->recvBits2 << 16);
        lobby = lobbyState;
        *(u32 *)&(*outputSlots)->status[1].floatValue = lobby->recvBits | ((u32)lobby->recvBits2 << 16);
    }
    lobbyState->recvBits = 0;
    lobbyState->recvBits2 = 0;
}

// dialog_msg_check(long, long) (0x020b26d0): picks the message id (halfword at +0x2c of the lobby state) shown in the title
// dialog from the lobby phase, and redraws the dialog when it changed. kind is the sort of the dialog, player the player
// index (0 for the local one)
void dialog_msg_check(s32 kind, s32 player) {
    LobbyState *lobby = lobbyState;
    u16 oldMsg = lobby->messageId;
    s32 phase = lobby->phase;
    s32 flag;

    if (phase == 7) {
        return;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        if (player == 0) {
            if (lobbyState->phase == 0) {
                if (kind == 1) {
                    LOBBY_MSG = 0x83f;
                } else if (kind == 4) {
                    LOBBY_MSG = 0x850;
                } else {
                    LOBBY_MSG = 0x840;
                }
            } else if (lobbyState->phase == 1 || lobbyState->phase == 2 || lobbyState->phase == 4) {
                LOBBY_MSG = 0x84b;
            } else if (lobbyState->phase == 5) {
                if (lobbyState->step == 1) {
                    LOBBY_MSG = 0x853;
                } else {
                    LOBBY_MSG = 0x852;
                }
            }
        } else {
            phase = lobbyState->phase;
            if (phase == 0) {
                if (kind == 4) {
                    LOBBY_MSG = 0x851;
                } else {
                    LOBBY_MSG = 0x841;
                }
            } else if ((u8)(s8)(phase - 1) <= 1) {
                LOBBY_MSG = 0x84c;
                lobbyState->messageDelayCount = 0;
            } else if (phase == 4) {
                flag = lobbyState->colorOwner[screenFlags.work->status[player].playerColor];
                if (flag != 0) {
                    s32 count = lobbyState->messageDelayCount;
                    if (count > 4) {
                        LOBBY_MSG = 0x84b;
                    } else {
                        lobbyState->messageDelayCount = count + 1;
                    }
                } else {
                    LOBBY_MSG = 0x84c;
                }
            } else if (phase == 5) {
                if (lobbyState->step == 1) {
                    LOBBY_MSG = 0x853;
                } else {
                    LOBBY_MSG = 0x852;
                }
            }
        }
    } else {
        LOBBY_MSG = 0x84d;
    }
    if (oldMsg != LOBBY_MSG) {
        knife_title_dialogDisp(LOBBY_MSG);
    }
}

// dialog_machiuke_joy() (0x020b2898): edge detection of the keys of the four players. The keys that were pressed in
// this frame (new bits) go to playerKeys, the current keys become the previous ones, and the key state of the
// machine is copied when the device is not in wireless mode
void dialog_machiuke_joy(void) {
    void *app;
    u32 i;
    u16 keys;
    u16 prev;

    Knife_Comm_WirelessManager_getInstance();
    app = KnifeApp_getInstance();
    for (i = 0; i < 4; i++) {
        keys = comWork.recv[i].keys;
        prev = ((u16 *)playerKeysPrev)[i];
        ((u16 *)playerKeys)[i] = keys & (keys ^ prev);
        ((u16 *)playerKeysPrev)[i] = keys;
    }
    if (KnifeApp_isWirelessMode(app) == 0) {
        playerKeys[0] = keysHeld;
        comWork.recv[0].keys = keysHeld;
    }
    comWork.send.keys = keysHeld;
}

// check_registered_player (0x020b292c): refreshes the status of the four players. When the name of a connected player
// differs from the registered one, the new name is stored and the lobby text of the player is drawn again; the name of a
// player who left is cleared.
void check_registered_player(void) {
    s32 i;
    SUBTASK_PLAYER_WORK *entries;
    const u16 *name;
    u32 len;
    u32 registeredLen;
    u32 j;

    for (i = 0; i < 4; i++) {
        entries = screenResources.work->status;
        GetSubtaskPlayerStatus(i, &entries[i]);
        if (entries[i].linkOk) {
            const ComPacket *packet = &comWork.recv[i];

            name = packet->name;
            registeredLen = Wstr_Length(lobbyPlayerNames[i]);
            len = Wstr_Length(name);
            if (registeredLen == len) {
                for (j = 0; j < len; j++) {
                    if (name[j] != lobbyPlayerNames[i][j]) {
                        screenResources.linkShown[i] = 0;
                        MI_CpuCopy8(name, lobbyPlayerNames[i], len * 2);
                        break;
                    }
                }
            } else {
                screenResources.linkShown[i] = 0;
                MI_CpuCopy8(name, lobbyPlayerNames[i], len * 2);
            }
        } else if ((s8)lobbyState->linkOk[i] != 0) {
            MI_CpuFill(lobbyPlayerNames[i], 0, 0x10);
            screenResources.linkShown[i] = 0;
        }
    }
}

// exchange_savedata() (0x020b2a5c): clears the exchange buffer and starts the exchange request
void exchange_savedata(void) {
    MIi_CpuClear32(0, gameState.slots, 0x20);
    ComRequest(3);
    comWork.holdFlag = 1;
}

// is_exchange_savedata_end() (0x020b2a90): TRUE when the exchange has ended
BOOL is_exchange_savedata_end(void) {
    if (comWork.result == 1) {
        return TRUE;
    }
    return FALSE;
}

// lobby_noop() (0x020b2aac): empty
void lobby_noop(void) {
}

// leaveLobby() (0x020b2ab0): leaves the wireless group (or disconnects) and resets the lobby block
void leaveLobby(void) {
    void *manager;
    BOOL result;
    s32 i;

    manager = Knife_Comm_WirelessManager_getInstance();
    if (lobbyState->localPlayerIndex == 0) {
        result = Knife_Comm_WirelessManager_endParent(manager);
    } else {
        result = Knife_Comm_WirelessManager_disconnect(manager);
    }
    if (result == 0) {
        return;
    }
    MachiukeStop();
    lobbyState->timer = 2;
    lobbyState->phase = 8;
    lobbyState->step = 0;
    screenFlags.lobbyResult = 1;
    screenFlags.lobbyNextScreen = 3;
    for (i = 0; i < 0x20; i++) {
        lobbyState->objects[(u8)i].visible = 0;
    }
}

#define OBJ(index) (&lobbyState->objects[index])

// Lobby step where players join: slides the panels in, handles the quit dialogs, lets the parent start the game with
// more than one player, keeps the advertised game info up to date and starts the save data exchange. Returns 0.
s32 update_recruits_friends(void) {
    void *manager = Knife_Comm_WirelessManager_getInstance();
    s32 state = ((Knife::Comm::WirelessManager *)manager)->getState();
    s32 done = 0;
    s32 i;

    switch (lobbyState->step) {
    case 0:
        UIObject_movePos(OBJ(0), 0x100000, 0, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(OBJ(4), 0x18000, 0xb4000, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(OBJ(2), 0x100000, 0xc0000, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(OBJ(29), lobbyStatusPanelPos[4].x << 12, lobbyStatusPanelPos[4].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(OBJ(30), lobbyStatusPanelPos[4].x << 12, lobbyStatusPanelPos[4].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
        lobbyState->step = 5;
        break;
    case 5:
        if (UIObject_getDurationRatio(OBJ(0)) == 0x1000) {
            done = 1;
        }
        break;
    case 0xf:
        if (UIObject_getDurationRatio(OBJ(29)) == 0x1000) {
            leaveLobby();
        }
        break;
    case 0x14:
        if (UIObject_getDurationRatio(OBJ(0)) == 0x1000) {
            lobbyState->step = 0;
            lobbyState->phase = 1;
            if (state == 8) {
                lobbyState->phase = 4;
            }
        }
        break;
    }
    if (Knife_Message_selectionDialog_isModal(&pauseDialogWindow)) {
        if (lobbyState->localPlayerIndex == 0 && lobbyState->playerCount == 1) {
            Knife_Message_selectionDialog_close(&pauseDialogWindow);
            lobbyState->isQuitConfirm = 0;
        }
    } else if (done) {
        if (lobbyState->step != 0x14) {
            if (Knife_Message_selectionDialog_getResult(&pauseDialogWindow) == 1 && pauseDialogWindow.selected == 1) {
                UIObject_movePos(OBJ(0), 0x100000, sTopPanelHiddenY << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(OBJ(4), 0x18000, (sListPanelHiddenY + 0xb4) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(OBJ(2), 0x100000, (sListPanelHiddenY + 0xc0) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(OBJ(29), -0x100000, 0, sViewMoveFrames, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(OBJ(30), -0x100000, 0, sViewMoveFrames, ANIMATION_CURVE_EASE_IN);
                lobbyState->step = 0xf;
                pauseDialogWindow.result = 0;
                MachiukeStop();
            }
            lobbyState->isQuitConfirm = 0;
        }
        if (playerKeys[lobbyState->localPlayerIndex] & 2) {
            done = 1;
            if (lobbyState->localPlayerIndex == 0) {
                if (lobbyState->playerCount > 1) {
                    lobbyState->isQuitConfirm = 1;
                    lobby_selection_dialogDisp(0x849, 0, 0);
                } else {
                    UIObject_movePos(OBJ(0), 0x100000, sTopPanelHiddenY << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(OBJ(4), 0x18000, (sListPanelHiddenY + 0xb4) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(OBJ(2), 0x100000, (sListPanelHiddenY + 0xc0) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(OBJ(29), -0x100000, 0, sViewMoveFrames, ANIMATION_CURVE_EASE_IN);
                    UIObject_movePos(OBJ(30), -0x100000, 0, sViewMoveFrames, ANIMATION_CURVE_EASE_IN);
                    lobbyState->step = 0xf;
                }
                SoundReq(0x44);
            } else {
                lobby_selection_dialogDisp(0x84a, 0, 0);
                SoundReq(0x44);
            }
        }
        if (ComGetStatus() & 0x40) {
            if (lobbyState->isQuitConfirm == 0) {
                if (playerKeys[0] & 1) {
                    CountBits(ComGetStatus() & 0xf);
                    if (lobbyState->playerCount > 1) {
                        lobbyState->isStartRequested = 1;
                        lobbyState->startDelayCount = 0;
                        if (state == 8) {
                            Knife_Comm_WirelessManager_setEntry(manager, 0);
                        }
                        SoundReq(0x3e);
                    } else {
                        SoundReq(0x40);
                    }
                }
            }
        }
    }
    if (lobbyState->localPlayerIndex == 0) {
        void *parent = Knife_Comm_WirelessManager_getInstance();
        s32 changed = 0;
        if (lobbyState->linkLevel != Knife_Comm_WirelessManager_getLinkLevel(parent)) {
            lobbyState->linkLevel = Knife_Comm_WirelessManager_getLinkLevel(parent);
            changed = 1;
        }
        if (Knife_Comm_WirelessManager_isCallPending(parent) == 0) {
            if (lobbyState->updateCounter % 180 == 0 || changed) {
                Knife_Comm_WirelessManager_updateUserGameInfo(parent);
                lobbyState->updateCounter = 0;
            }
        }
        lobbyState->updateCounter++;
    }
    if (lobbyState->step != 0x14 && lobbyState->phase != 1 && lobbyState->isStartRequested != 0) {
        if (ComGetStatus() & 0x40) {
            if (lobbyState->startDelayCount == 8) {
                UIObject_movePos(OBJ(0), 0x100000, sTopPanelHiddenY << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(OBJ(4), 0x18000, (sListPanelHiddenY + 0xb4) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(OBJ(2), 0x100000, (sListPanelHiddenY + 0xc0) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
                screenResources.gameStartChoice = 2;
                lobbyState->step = 0x14;
                gameState.playerCount = CountBits(ComGetStatus() & 0xf);
                exchange_savedata();
                Knife_Message_selectionDialog_close(&pauseDialogWindow);
            }
            lobbyState->startDelayCount++;
        } else {
            lobbyState->isStartRequested = 0;
            SoundReq(0x40);
        }
    }
    SubtaskStatusWork **oam = &subTaskWork;
    addOamUiObj((*oam)->oam, 0x10, OBJ(0));
    addOamUiObj((*oam)->oam, 0x10, OBJ(4));
    if (lobbyState->localPlayerIndex == 0) {
        if (lobbyState->playerCount > 1) {
            if (ComGetStatus() & 0x40) {
                lobbyState->objects[2].cellPlayer->cursor.speed = 0;
                NNS_G2dSetCellAnimationCurrentFrame(lobbyState->objects[2].cellPlayer, 0);
            }
        } else {
            lobbyState->objects[2].cellPlayer->cursor.speed = 0;
            NNS_G2dSetCellAnimationCurrentFrame(lobbyState->objects[2].cellPlayer, 1);
        }
        addOamUiObj((*oam)->oam, 0x10, OBJ(2));
    }
    return 0;
}
#undef OBJ

#define OBJ(index) (&lobbyState->objects[index])

// Colour selection step shared by the wireless child and the single-player paths
#define CHANGE_COLOR(PLAYER, KEYS) do { \
    SUBTASK_PLAYER_WORK *status = (*work)->status;\
    status += PLAYER;\
    u32 lowest = 1;\
    if (PLAYER == 0) {\
        lowest = 0;\
    }\
    u32 flag = status->playerColor;\
    s8 next = (s8)flag;\
    if ((KEYS) == 0x20) {\
        if (flag > lowest) {\
            next = (s8)(flag - 1);\
        } else {\
            next = 3;\
        }\
    } else if ((KEYS) == 0x10) {\
        if (flag < 3) {\
            next = (s8)(flag + 1);\
        } else {\
            next = (s8)lowest;\
        }\
        side = 1;\
    }\
    if (next != flag) {\
        subtask_setFlag(PLAYER, next);\
        SoundReq(0x3d);\
        (&(*work)->indicatorCountdown)[side] = 4;\
    } \
} while (0)

// Lobby step of the colour choice: slides the panels in, then left and right move the colour and A picks it (a child
// sends the choice to the parent); in single player, B goes back to the file select. Returns 0.
s32 update_color_choice(void) {
    s32 done = 0;
    s32 one = 1;
    s32 i;

    switch (lobbyState->step) {
    case 0:
        UIObject_movePos(OBJ(1), 0x100000, 0, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(OBJ(3), 0x100000, 0xc0000, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(OBJ(29), lobbyStatusPanelPos[4].x << 12, lobbyStatusPanelPos[4].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
        UIObject_movePos(OBJ(30), lobbyStatusPanelPos[4].x << 12, lobbyStatusPanelPos[4].y << 12, sViewMoveFrames, ANIMATION_CURVE_EASE_OUT);
        lobbyState->step = 5;
        if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
            UIObject_movePos(OBJ(4), 0x18000, 0xb4000, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        }
        break;
    case 5:
        if (UIObject_getDurationRatio(OBJ(29)) == 0x1000) {
            done = 1;
        }
        break;
    case 10:
        UIObject_movePos(OBJ(1), 0x100000, sTopPanelHiddenY << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(OBJ(3), 0x100000, (sListPanelHiddenY + 0xc0) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(OBJ(29), -0x100000, 0, sViewMoveFrames, ANIMATION_CURVE_EASE_IN);
        UIObject_movePos(OBJ(30), -0x100000, 0, sViewMoveFrames, ANIMATION_CURVE_EASE_IN);
        lobbyState->step = 0xf;
        if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
            UIObject_movePos(OBJ(4), 0x18000, (sListPanelHiddenY + 0xb4) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
        }
        break;
    case 0xf:
        if (UIObject_getDurationRatio(OBJ(29)) == 0x1000) {
            lobbyState->timer = 2;
            lobbyState->phase = 8;
            lobbyState->step = 0;
            screenFlags.lobbyResult = 1;
            screenFlags.lobbyNextScreen = 2;
            screenResources.gameStartChoice = 0;
        }
        break;
    case 0x14:
        if (UIObject_getDurationRatio(OBJ(1)) == 0x1000) {
            lobbyState->phase = 7;
            lobbyState->timer = 0x1e;
            lobbyState->step = 0;
            knife_title_dialogDelete();
        }
        break;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) && is_exchange_savedata_end()) {
        ComFinishNoResult();
    }
    if (done) {
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
            if (lobbyState->localPlayerIndex > 0) {
                s32 side = 0;
                SubtaskStatusWork **work = &subTaskWork;
                CHANGE_COLOR(lobbyState->localPlayerIndex, playerKeys[lobbyState->localPlayerIndex]);
            }
            if (playerKeys[lobbyState->localPlayerIndex] == 1) {
                lobbyState->phase = 2;
                s8 colorFlag = subtask_getFlag(lobbyState->localPlayerIndex);
                lobbyState->recvBits = ((u32)lobbyState->localPlayerIndex << 24 >> 16) | 0x1000 | (colorFlag & 0xff);
            }
        } else {
            if (lobbyState->localPlayerIndex == 0) {
                s32 side = 0;
                SubtaskStatusWork **work = &subTaskWork;
                CHANGE_COLOR(1, keysPressed);
                UIPos2 pos = lobbyColorPanelPos;
                lobbyState->objects[27].durationFP = 0;
                lobbyState->objects[27].pos.x = (u32)pos.x << 12;
                lobbyState->objects[27].pos.y = (u32)pos.y << 12;
                addOamUiObj((*work)->oam, 0x10, OBJ(27));
            }
            if (keysPressed == 2) {
                lobbyState->step = 10;
                SoundReq(0x44);
            }
            if (keysPressed == 1) {
                UIObject_movePos(OBJ(1), 0x100000, sTopPanelHiddenY << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
                UIObject_movePos(OBJ(3), 0x100000, (sListPanelHiddenY + 0xc0) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
                if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                    UIObject_movePos(OBJ(4), 0x18000, (sListPanelHiddenY + 0xb4) << 12, sPanelMoveFrames, ANIMATION_CURVE_EASE_IN);
                }
                lobbyState->colorOwner[(*(u32 *)((u8 *)screenFlags.work + 0x478) << 28) >> 30] = 1;
                lobbyState->playerFlags[1] = 1;
                lobbyState->step = 0x14;
                lobbyState->panelMode[1] = 0;
                SoundReq(0x3e);
                SoundReq(0xc7);
            }
        }
    }
    addOamUiObj(subTaskWork->oam, 0x10, OBJ(1));
    addOamUiObj(subTaskWork->oam, 0x10, OBJ(4));
    addOamUiObj(subTaskWork->oam, 0x10, OBJ(3));
    return 0;
}
#undef CHANGE_COLOR
#undef OBJ

// Waits for the answer to a colour request: 1 accepts it (phase 4), 2 refuses it (back to phase 1). Returns 0.
extern "C" s32 update_colno_req_wait(void) {
    s32 received = getReciveParam(lobbyState->localPlayerIndex) & 3;
    if (received == 1) {
        lobbyState->step = 0;
        lobbyState->phase = 4;
        lobbyState->playerFlags[lobbyState->localPlayerIndex] = 1;
        SoundReq(0xc5);
        SoundReq(0x3e);
    } else if (received == 2) {
        lobbyState->phase = 1;
        SoundReq(0x40);
    }
    SubtaskStatusWork **oam = SUBTASK_WORK;
    addOamUiObj((*oam)->oam, 0x10, &lobbyState->objects[1]);
    addOamUiObj((*oam)->oam, 0x10, &lobbyState->objects[4]);
    addOamUiObj((*oam)->oam, 0x10, &lobbyState->objects[3]);
    return 0;
}

// Waits until the parent accepts that a colour is given back, then returns to phase 1. Returns 0.
s32 update_colcancel_req_wait(void) {
    if ((getReciveParam(lobbyState->localPlayerIndex) & 3) == 1) {
        lobbyState->phase = 1;
        SoundReq(0x40);
    }
    SubtaskStatusWork **oam = SUBTASK_WORK;
    addOamUiObj((*oam)->oam, 0x10, &lobbyState->objects[1]);
    addOamUiObj((*oam)->oam, 0x10, &lobbyState->objects[4]);
    addOamUiObj((*oam)->oam, 0x10, &lobbyState->objects[3]);
    return 0;
}

// update_confirm() (0x020b3b28): colour confirmation of the lobby. In state 0 the confirm panel slides in; in state 5 the
// parent waits for the slide to end and the children press the button; when everything is confirmed the phase moves on.
// Returns 0
s32 update_confirm(void) {
    s32 zero = 0;
    s32 done = 0;
    UIObject *objects;

    switch (lobbyState->step) {
    case 0:
        UIObject_movePos(&lobbyState->objects[3], 0x100000, 0xc0000, sPanelMoveFrames, ANIMATION_CURVE_EASE_OUT);
        lobbyState->step = 5;
        lobbyState->timer = 5;
        objects = lobbyState->objects;
        objects[5].blinking = 1;
        objects[5].frameCounter = done;
        break;
    case 5:
        if (UIObject_getDurationRatio(&lobbyState->objects[1]) == 0x1000) {
            done = 1;
        }
        break;
    case 10:
        break;
    case 15:
        break;
    }
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) && is_exchange_savedata_end()) {
        ComFinishNoResult();
    }
    if (done && (((u16 *)playerKeys)[lobbyState->localPlayerIndex] & 2) && lobbyState->localPlayerIndex != 0) {
        s8 f = subtask_getFlag(lobbyState->localPlayerIndex);
        lobbyState->recvBits = (((u32)lobbyState->localPlayerIndex << 24) >> 16) | 0x2000 | (f & 0xff);
        lobbyState->phase = 3;
        lobbyState->step = zero;
    }
    if (isFinishedColorChoiceAllPlayers()) {
        lobbyState->timer = lobbyState->timer - 1;
        if (lobbyState->timer == 0) {
            ComFinishNoResult();
            lobbyState->objects[3].cellPlayer->cursor.speed = zero;
            NNS_G2dSetCellAnimationCurrentFrame(lobbyState->objects[3].cellPlayer, zero);
            subtask_dialogCreate(9, (lobbyState->localPlayerIndex + 1) & 0xff, lobbyState->dialogCharBuffer, pauseDialogBuffer);
            lobbyState->phase = 5;
            lobbyState->step = zero;
            lobbyState->timer = zero;
            SoundReq(0x3e);
            SoundReq(0xc5);
        }
    } else {
        lobbyState->timer = 5;
    }
    if (lobbyState->localPlayerIndex == 0) {
        if (!isFinishedColorChoiceAllPlayers()) {
            lobbyState->objects[3].visible = zero;
        }
        addOamUiObj(&screenFlags.work->oam[0], 0x10, &lobbyState->objects[3]);
    } else {
        addOamUiObj(&screenFlags.work->oam[0], 0x10, &lobbyState->objects[5]);
    }
    return 0;
}

// update_confirm_wait() (0x020b3d70): waits for every player to confirm the colour. When all did, the phase becomes 7
// (timer 30) and the dialog goes away. Until then the A button of the local player confirms (the confirmation is sent
// in the receive bits of a child), and the confirmed state shows the waiting icon. Returns 0
s32 update_confirm_wait(void) {
    s32 confirmed;
    LobbyState *lobby;
    s32 zero;
    s32 isParent;
    UIObject *objects;

    if (isFinishedColorConfirmAllPlayers()) {
        lobbyState->phase = 7;
        lobbyState->timer = 0x1e;
        zero = 0;
        lobbyState->step = zero;
        knife_title_dialogDelete();
        subtask_dialogDelete();
        return zero;
    }
    lobby = lobbyState;
    confirmed = lobby->step;
    if (confirmed == 0 && (((u16 *)playerKeys)[lobby->localPlayerIndex] & 1)) {
        isParent = lobby->localPlayerIndex;
        if (isParent == 0) {
            lobby->confirmed[0] = 1;
        } else {
            u32 id = isParent & 0xff;
            lobby->recvBits = (id << 8) | 0x3000 | id;
        }
        SoundReq(0x3e);
        lobbyState->step = 1;
        objects = lobbyState->objects;
        objects[5].blinking = 1;
        objects[5].frameCounter = 0;
        return 0;
    }
    if (confirmed != 0) {
        subtask_dialogDelete();
        addOamUiObj(&screenFlags.work->oam[0], 0x10, &lobbyState->objects[5]);
    } else {
        displink(screenFlags.work->status[lobby->localPlayerIndex].playerColor);
    }
    return 0;
}

// lobby_updateNone() (0x020b3ea0, provisional name): update step without work, returns 0
s32 lobby_updateNone(void) {
    return 0;
}

// update_change_stage (0x020b3ea8): counts the lobby timer down through the fade to the chosen stage
s32 update_change_stage(void) {
    switch (lobbyState->step) {
    case 0:
        lobbyState->timer--;
        if (lobbyState->timer == 0) {
            subTask_init_bg3(0xf, -1, -1);
            lobbyState->step = 5;
            lobbyState->timer = 0x40;
        }
        break;
    case 5:
        lobbyState->timer--;
        screenFlags.bg3OfsX = 0;
        screenFlags.bg3OfsY = lobbyState->timer;
        if (lobbyState->timer == 0) {
            lobbyState->timer = 0x3c;
            lobbyState->step = 10;
            OpeningTaskPrepareFinalize();
            blendRequest.resetValue = -1;
            eff_white_out_init(0x888);
            FadeSet(3, 8);
            SoundReq(0x80040000);
        }
        break;
    case 10:
        lobbyState->timer--;
        if (lobbyState->timer == 0) {
            lobbyState->taskRequest = 5;
        }
        break;
    }
    return 0;
}

// update_change_filesel() (0x020b3fcc): counts the timer of the lobby down. At 1 the display control register is set
// for the file select, at 0 the phase is set to 4 (parent) and the wait value 0x8007 is stored. Returns 0
s32 update_change_filesel(void) {
    LobbyState *lobby;

    lobby = lobbyState;
    lobby->timer = lobby->timer - 1;
    lobby = lobbyState;
    if (lobby->timer == 1) {
        u32 *displayControl = (u32 *)0x04001000;
        *displayControl = (*displayControl & ~0x1f00) | 0x1900;
    } else if (lobby->timer == 0) {
        if (lobby->localPlayerIndex != 0) {
            screenFlags.lobbyNextScreen = 4;
        }
        lobby->taskRequest = 0x8007;
    }
    return 0;
}

static inline LobbyState *currentLobby(void) {
    return lobbyState;
}

// In wireless play, reloads the two panel screens, clears the areas of the four player panels and sends the screens.
void subtask_draw_status_clear(void) {
    if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) return;
    LobbyState *lobby = currentLobby();
    MIi_CpuCopyFast((u8 *)screenResources.bg[1].info.scrChunk->rawData, lobby->bg1ScreenBuffer, 0x600);
    lobby = currentLobby();
    MIi_CpuCopyFast((u8 *)screenResources.bg[2].info.scrChunk->rawData, lobby->bg2ScreenBuffer, 0x600);
    lobby = currentLobby();
    u8 *bufferA = (u8 *)lobby->bg1ScreenBuffer;
    u8 *bufferB = (u8 *)lobby->bg2ScreenBuffer;
    for (u32 row = 0; row < 4; ++row) {
        u32 y = row * subtaskPanelRowSpacing;
        set_bg_NULL_xywh(bufferA, 2, y + 4, 28, 4);
        set_bg_NULL_xywh(bufferB, 2, y + 4, 28, 4);
    }
    DC_FlushRange(bufferA, 0x600);
    subTaskSendScr(1, bufferA, 0, 0x600);
    DC_FlushRange(bufferB, 0x600);
    subTaskSendScr(2, bufferB, 0, 0x600);
}

#define OBJECT(index) (&lobbyState->objects[index])

// First cell row of the panel of player i. (The const on i decides the register of the loop counter in subtask_draw_status.)
static inline s32 PanelRow(const s32 i) {
    return i * subtaskPanelRowSpacing;
}

// Top of the panel of player i in pixels
static inline s32 PanelTop(const s32 i) {
    return i * (subtaskPanelRowSpacing * 8);
}

// Left edge of a picture that starts shift pixels left of x, in 20.12 fixed point
static inline s32 IconLeft(s32 x, s32 shift) {
    return (x - shift) << 12;
}

// Places an object at x, y (20.12 fixed point) and queues its sprites
static inline void DrawIcon(u8 index, s32 x, s32 y) {
    OBJECT(index)->durationFP = 0;
    OBJECT(index)->pos.x = x;
    OBJECT(index)->pos.y = y;
    addOamUiObj(screenResources.work->oam, 16, OBJECT(index));
}

// Object index of the link picture of a player: 14 to 17, or 18 to 21 when the player's flag is not set
static inline u8 LinkObjectIndex(const SubtaskStatusDrawArgs *args, s32 i) {
    return args->playerFlag[i] ? args->playerColor[i] + 14 : args->playerColor[i] + 18;
}

// Draws the player panels (four in wireless play, two otherwise) as args says: save status or colour choice, the arrows
// and link pictures and the marker of the local player, then sends the screens.
void subtask_draw_status(const SubtaskStatusDrawArgs *args) {
    MIi_CpuCopyFast((u8 *)screenResources.bg[1].info.scrChunk->rawData, lobbyState->bg1ScreenBuffer, 0x600);
    MIi_CpuCopyFast((u8 *)screenResources.bg[2].info.scrChunk->rawData, lobbyState->bg2ScreenBuffer, 0x600);
    s32 x;
    u8 *bg;
    s32 single;
    s32 row;
    SubtaskStatusSlot *slot;
    s32 palette;
    s32 count;
    s32 py1;
    s32 py2;
    u8 *pal;
    s32 i;
    single = 0;
    bg = (u8 *)lobbyState->bg1ScreenBuffer;
    pal = (u8 *)lobbyState->bg2ScreenBuffer;
    count = 4;
    if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        count = 2;
        single = 1;
    }
    for (i = 0; i < count; i++) {
        slot = &screenResources.slots[i];
        SUBTASK_PLAYER_WORK &status = screenResources.work->status[i];
        if (lobbyState->playerAvailability[i] < 6) {
            row = PanelRow(i);
            set_bg_NULL_xywh(bg, 2, row + 4, 28, 4);
            set_bg_NULL_xywh(pal, 2, row + 4, 28, 4);
            continue;
        }
        if (args->panelMode[i] == 0) {
            if (single) {
                if (i == 0) {
                    subtask_draw_player_status(bg, pal, &status, PanelRow(i), args->palette[i]);
                } else {
                    set_bg_pal_xywh(pal, 2, PanelRow(i) + 4, 28, 4, args->palette[i]);
                }
            } else {
                subtask_draw_player_status(bg, pal, &status, PanelRow(i), args->palette[i]);
            }
        } else if (args->panelMode[i] == 1) {
            for (u32 j = 0; j < 3; ++j) {
                set_bg_char_8_8(pal, j + 26, PanelRow(i) + 4, 3, 2);
                set_bg_char_8_8(pal, j + 26, PanelRow(i) + 5, 3, 0x22);
            }
            for (u32 j = 0; j < 10; ++j) {
                set_bg_char_8_8(pal, j + 8, PanelRow(i) + 6, 3, 0x22);
                set_bg_char_8_8(pal, j + 8, PanelRow(i) + 7, 3, 0x42);
            }
            set_bg_pal_xywh(pal, 2, PanelRow(i) + 4, 28, 4, args->palette[i]);
            set_bg_NULL_xywh(bg, 19, PanelRow(i) + 4, 10, 2);
            set_bg_NULL_xywh(bg, 8, PanelRow(i) + 6, 21, 2);
            s32 y = PanelTop(i);
            x = args->xOffset;
            palette = 5;
            if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                if (status.isLocal && screenResources.work->indicatorCountdown > 0) {
                    screenResources.work->indicatorCountdown--;
                    palette = 4;
                }
                if (status.isLocal) {
                    s32 n = subtask_draw_oam(x + 27, y + 44, 0x144, palette, (GXOamShape)0x8000, screenResources.work->oam);
                    PushOam(screenResources.work, n);
                }
            } else {
                if (screenResources.work->indicatorCountdown > 0) {
                    screenResources.work->indicatorCountdown--;
                    palette = 4;
                }
                s32 n = subtask_draw_oam(x + 27, y + 44, 0x144, palette, (GXOamShape)0x8000, screenResources.work->oam);
                PushOam(screenResources.work, n);
            }
            s32 paletteAlt = 5;
            if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                if (status.isLocal && screenResources.work->indicatorCountdownAlt > 0) {
                    screenResources.work->indicatorCountdownAlt--;
                    paletteAlt = 4;
                }
                if (status.isLocal) {
                    s32 n = subtask_draw_oam_eff(args->xOffset + 53, y + 44, 0x144, paletteAlt, (GXOamShape)0x8000, screenResources.work->oam,
                                                 (GXOamEffect)0x10000000);
                    PushOam(screenResources.work, n);
                }
            } else {
                if (screenResources.work->indicatorCountdownAlt > 0) {
                    screenResources.work->indicatorCountdownAlt--;
                    paletteAlt = 4;
                }
                s32 n = subtask_draw_oam_eff(args->xOffset + 53, y + 44, 0x144, paletteAlt, (GXOamShape)0x8000, screenResources.work->oam,
                                             (GXOamEffect)0x10000000);
                PushOam(screenResources.work, n);
            }
            if (!KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
                x = IconLeft(args->xOffset + 112, 24);
                py1 = (PanelTop(i) + 50) << 12;
                DrawIcon(i + 6, x, py1);
                x = IconLeft(args->xOffset + 120, 24);
                DrawIcon(i + 10, x, py1);
            } else if (status.isLocal) {
                x = IconLeft(args->xOffset + 112, 0);
                py2 = (PanelTop(i) + 56) << 12;
                DrawIcon(i + 6, x, py2);
                x = IconLeft(args->xOffset + 120, 0);
                DrawIcon(i + 10, x, py2);
            }
        } else if (args->panelMode[i] == 2) {
            row = PanelRow(i);
            set_bg_NULL_xywh(bg, 2, row + 4, 28, 4);
            set_bg_NULL_xywh(pal, 2, row + 4, 28, 4);
        }
        if (status.isLocal && status.linkOk) {
            slot->frameCount++;
            if (slot->frameCount % 30 == 0) {
                slot->blinkStep++;
            }
            if ((slot->blinkStep & 1) == 0) {
                x = args->xOffset + (slot->x >> 12) - 12;
                s32 y = PanelRow(i) * 8 + 48;
                palette = args->playerColor[i] + 7;
                if (args->panelMode[i] != 0 && i != 0) {
                    x += 32;
                } else if (args->mode != 2) {
                    x -= 2;
                    y -= 6;
                    if (i > 0) {
                        palette = 11;
                    }
                }
                s32 n = subtask_draw_oam_you(x, y, palette, screenResources.work->oam);
                PushOam(screenResources.work, n);
            }
        }
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) && status.linkOk) {
            s32 y = PanelTop(i);
            x = args->xOffset + 17;
            s32 tile = i * 2 + 0x104;
            palette = args->playerColor[i] + 7;
            if (args->mode != 2 && i > 0) {
                palette = 11;
            }
            s32 n = subtask_draw_oam(x, y + 33, tile, palette, (GXOamShape)0x4000, screenResources.work->oam);
            PushOam(screenResources.work, n);
        }
        if (args->panelMode[i] == 1 && status.isLocal) {
            UIPos2 p = lobbyStatusMarkerPos;
            p.y = lobbyState->localPlayerIndex * 32 + 48;
            OBJECT(27)->durationFP = 0;
            OBJECT(27)->pos.x = p.x << 12;
            OBJECT(27)->pos.y = p.y << 12;
            addOamUiObj(screenResources.work->oam, 16, OBJECT(27));
        }
        if (args->mode == 2 && status.linkOk) {
            s32 ox = slot->x + (args->xOffset << 12);
            s32 py = (PanelRow(i) * 8 + 48) << 12;
            s32 index = LinkObjectIndex(args, i);
            UIPos2 pos = {ox, py};
            UIObject *obj = OBJECT((u8)index);
            obj->pos.x = pos.x;
            obj->pos.y = pos.y;
            addOamUiObj(screenResources.work->oam, 16, OBJECT((u8)index));
        }
    }
    DC_FlushRange(bg, 0x600);
    subTaskSendScr(1, bg, 0, 0x600);
    DC_FlushRange(pal, 0x600);
    subTaskSendScr(2, pal, 0, 0x600);
}
#undef OBJECT

// lobby_selection_dialogDisp(unsigned long, long, unsigned char) (0x020b4bf0): sets the palette of the lobby dialog, builds
// the message screen info of the dialog window at the given row of the dialog buffer and opens it as a modal
#pragma opt_propagation off
void lobby_selection_dialogDisp(u32 msgId, s32 index, u8 flag) {
    KnifeMsgScrn info;
    u8 *buffer = pauseDialogBuffer + (index << 6);
    u8 *charBase = (u8 *)G2S_GetBG0CharPtr();
    u16 *pal = (u16 *)0x5000400; // sub BG palette

    pal[0xe1] = 0x4863;
    pal[0xe2] = 0x6524;
    pal[0xe3] = 0x7e44;
    pal[0xe4] = 0x7e44 + 0xe1;
    pal[0xe5] = 0x7fb5;
    pal[0xee] = 0x7fb5 + 0x4a;
    pal[0xef] = 0x4863 - 0x3c00;
    pal[0xb6] = 0xe5f;
    pal[0xb7] = 0xe5f + 0xa0;
    pal[0xb8] = 0xe5f + 0x140;
    pal[0xbf] = 0x4863 - 0x3c00;
    MI_CpuFill(&info, 0, 0x38);
    info.charBase = charBase + 0x400;
    info.styleFlags = 0xe7;
    info.layoutFlags = 0x11;
    info.lineHeight = 2;
    info.screenBuffer = (u16 *)buffer;
    info.charInfo = 0xe020;
    info.paletteSel = 0xf;
    info.unk_15 = 1;
    info.unk_18[0] = 6;
    info.widthPx = 0xf0;
    info.appWork = &KnifeApp_getInstance()->screenTokenizer;
    Knife_Message_selectionDialog_initWithMsgScrn(&pauseDialogWindow, &info);
    pauseDialogWindow.highlightPalette = 0xb;
    Knife_Message_selectionDialog_setVisible(&pauseDialogWindow, 1);
    Knife_Message_selectionDialog_doModal(&pauseDialogWindow, (u16)msgId, index, flag, 1);
    lobbySavedVramSlot = *(u32 *)data_02117e60;
    *(u32 *)data_02117e60 = 0;
}
#pragma opt_propagation reset

// lobby_selection_dialogUpdate() (0x020b4d68): updates the selection dialog window, flushes its 0x600 byte screen block
// and sends it to the VBlank queue. Returns 0
s32 lobby_selection_dialogUpdate(void) {
    Knife_Message_selectionDialog_update(&pauseDialogWindow);
    DC_FlushRange(pauseDialogBuffer, 0x600);
    subTaskSendScr(0, pauseDialogBuffer, 0, 0x600);
    return 0;
}

#define OBJECTS (lobbyState->objects)
// Draws the link picture of colour value (object 0x17 + value) at its fixed position.
void displink(s32 value) {
    UIPos2 pos = lobbyLinkIconPos;
    u8 index = value + 0x17;
    OBJECTS[index].durationFP = 0;
    OBJECTS[index].pos.x = (u32)pos.x << 12;
    OBJECTS[index].pos.y = (u32)pos.y << 12;
    OBJECTS[index].priority = 0;
    addOamUiObj(&screenFlags.work->oam[0], 0x10, &OBJECTS[index]);
}
#undef OBJECTS

// The lobby variables; mwcc orders them by size.
LobbyState *lobbyState;
u32 lobbySavedVramSlot;
u16 lobbyPlayerNames[4][8];
LobbyState lobbyStateStorage;
