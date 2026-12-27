#include "engine/functions.h"
#include "knife/comm/comm.h"
#include "knife/message/lobby.h"
#include "game/scene.h"
#include "engine/effect_state.h"
#include "engine/blend_request.h"
#include "engine/display_state.h"
#include "engine/map_state.h"
#include "engine/cockpit_state.h"
#include "engine/pltt_upload_mask.h"
#include "engine/vblank_request.h"
#include "engine/disp_reset.h"
#include "sdk/gx/gx.h"
#include "global.h"
#include "engine/player.h"
#include "engine/com_work.h"
#include "game/keyread.h"
#include "knife/comm/wirelessmanager.h"
#include "engine/multisio_save.h"
#include "engine/string16_copy.h"
#include "knife/comm/wireless_manager.h"
#include "engine/misc.h"
#include "knife/app/knife_app.h"

// Title screen: the sub steps of the title step of the opening task, and the title dialog box.

// title_init() (0x020527f0): sets up the title screen once the previous fade has finished: clears the display shadow,
// OAM and VRAM areas, loads the title graphics and colors, configures the BG layers and starts the effect state.
void title_init(void) {
    volatile u32 *dispcnt = (volatile u32 *)0x04000000;
    u8 zero = 0;
    u32 loadSlot;

    if (blendRequest.blendEnabled != 0) {
        return;
    }
    GX_DispOff();
    *dispcnt = ConvertDispCntToTWL(zero, *dispcnt);
    displayState.displayFlags = 0x40;
    MIi_CpuClearFast(0xc0, (void *)0x07000000, 0x400);
    MIi_CpuClearFast(0xc0, objAffineSet, 0x800);
    MIi_CpuClearFast(zero, mdmaQueue, 0x200);
    frameReady = zero;
    drawBufferIndex = zero;
    mdmaQueueWritePtr = (u32)mdmaQueue;
    mdmaQueueEnd = (u32)(mdmaQueue + 0x100);
    objOamWritePtr = (u32)objAffineSet;
    MessageInitialize();
    ObjWorkPoolClear();
    ObjMoveInit();
    MIi_CpuClearFast(zero, (void *)0x0601c000, 0x200);
    MIi_CpuClearFast(zero, (void *)0x06000800, 0x800);
    CgLoad(5);
    loadSlot = 3;
    DataLoad(loadSlot);
    plttUploadMainPendingMask = zero;
    SetCgColor(zero, 0x6739);
    displayState.blendCnt = 0x3c64;
    displayState.bg[0].scrollY = zero;
    displayState.bg[0].cnt = 0x114;
    displayState.bg[0].buffer = hudTileMap;
    displayState.bg[1].scrollX = 0xfff8;
    displayState.bg[1].scrollY = 0xfff0;
    displayState.bg[1].cnt = 0x220 - loadSlot;
    displayState.bg[2].scrollX = zero;
    displayState.bg[2].scrollY = 0x5b;
    displayState.bg[3].scrollX = zero;
    displayState.bg[3].scrollY = 0x5b;
    mapState.scrollX = zero;
    mapState.scrollY = 0x5b;
    SetTblSetWorks(titleSetTable);
    titleDialogBlock.savedDispMode = *dispcnt & 0x300010;
    *dispcnt = (*dispcnt & 0xffcfffef) | 0x100010;
    effectState.messageIndex = zero;
    taskSubStep++;
    effectState.timer = 4;
}

// Title sub step: after the timer, turns the display on and fades in.
void title_wait(void) {
    effectState.timer = effectState.timer - 1;
    if (effectState.timer != 0) {
        return;
    }
    displayState.displayFlags = 0x1f40;
    GX_DispOn();
    blendRequest.resetValue = -1;
    PaletteFade_ClearBufferFlag();
    FadeSet(2, 8);
    taskSubStep++;
}

// Empty title sub step.
void Scene_NoOp(void) {
}

// Title sub step that only fetches the wireless manager and the application instance.
void title_move(void) {
    Knife_Comm_WirelessManager_getInstance();
    KnifeApp_getInstance();
}

// title_machiuke_joy (0x02052a80): per-frame key update of the waiting screen. For each of the four players it takes
// the key word from the exchange work (stride 0x34, 0xffff = no data), derives the newly pressed keys against the
// previous frame and remembers the word. Without a wireless session player 0's key word comes from keysHeld.
void title_machiuke_joy(void) {
    void *app;
    u16 i;
    Knife_Comm_WirelessManager_getInstance();
    app = KnifeApp_getInstance();
    for (i = 0; i < 4; i++) {
        u16 key = comWork.recv[i].keys;
        if (key != 0xffff) {
            playerKeys[i] = key & ~((u16 *)playerKeysPrev)[i];
        } else {
            playerKeys[i] = 0;
        }
        ((u16 *)playerKeysPrev)[i] = key;
    }
    if (KnifeApp_isWirelessMode(app) == 0) {
        playerKeys[0] = keysHeld;
        comWork.recv[0].keys = keysHeld;
    }
    comWork.send.keys = keysHeld;
}

// Connection data sent to the parent with Knife::Comm::WirelessManager::connect (0x34 bytes are sent; the name, the
// packed status bits and the rupee value are the start of the member record that ends up in comWork.recv[]).
typedef struct TitleConnectInfo {
    /* 00 */ u16 name[8];
    /* 10 */ ComPacketBits bits;
    /* 14 */ u32 value;
} TitleConnectInfo;

// The save index is read through a cast pointer: mwcc then reloads it after every store into the (address-taken)
// connect data, as the original does; a plain multiSioSelect.index is loaded once.
#define SELECTED_ENTRY (saveSlots[((MultiSioSelect *)&multiSioSelect)->index])

// title_machiuke() (0x02052b3c): the title screen waiting for the other players. B leaves the screen (after a short
// guard time following a held A or B). Offline, once the link has been up for two seconds A or START starts the game.
// Online, the wireless manager is shut down on leaving, reset when it reports an error, connects to the first parent
// found while scanning (state 5) and once connected (states 8 and 11) A or START starts the game.
void title_machiuke(void) {
    TitleConnectInfo info;
    void *manager;
    void *app;
    s32 state;
    s32 parentCount;
    s32 i;
    void *parent;

    parentCount = 0; // also the 0 every exit path below stores (the original reuses it)
    manager = Knife_Comm_WirelessManager_getInstance();
    app = KnifeApp_getInstance();
    if (effectState.timer != 0) {
        effectState.timer--;
    }
    if (keysHeld & 9) {
        effectState.timer = 4;
    }
    if (!KnifeApp_isWirelessMode(app)) {
        if (effectState.timer == 0 && (keysPressed & 2)) {
            taskSubStep--;
            MachiukeStop();
            MakeFadeBuff256(parentCount);
            title_MakeFadeBuff256(blendRequest.blendColor, parentCount);
            blendRequest.resetValue = parentCount - 1;
            PaletteFade_ClearBufferFlag();
            effectState.messageIndex = parentCount;
            return;
        }
        if (ComGetStatus() & 0x40) {
            if (++effectState.frames <= 0x78) {
                return;
            }
            effectState.progress |= 0x80;
            title_machiuke_joy();
            if (playerKeys[0] & 9) {
                effectState.phase = parentCount;
                taskSubStep++;
                gameState.playerCount = CountBits(ComGetStatus() & 0xf);
                ComFinishNoResult();
                blendRequest.resetValue = parentCount - 1;
                PaletteFade_ClearBufferFlag();
                FadeSet(3, 8);
                SoundReq(0x80040000);
            }
            playerKeys[0] = parentCount;
        } else {
            effectState.progress &= 0x7f;
            effectState.frames = parentCount;
        }
        return;
    }
    state = ((Knife::Comm::WirelessManager *)(manager))->getState();
    if (Knife_Comm_WirelessManager_isCallPending(manager)) {
        return;
    }
    if (state == 2) {
        Knife_Comm_WirelessManager_turnOff(manager);
        while (state != 0) {
            OS_WaitVBlankIntr();
            Knife_Comm_WirelessManager_update(manager);
            state = ((Knife::Comm::WirelessManager *)(manager))->getState();
        }
        taskSubStep--;
        MachiukeStop();
        MakeFadeBuff256(parentCount);
        title_MakeFadeBuff256(blendRequest.blendColor, parentCount);
        blendRequest.resetValue = parentCount - 1;
        PaletteFade_ClearBufferFlag();
        effectState.messageIndex = parentCount;
    } else if (state == 0xe || state == 0xf) {
        Knife_Comm_WirelessManager_reset(manager);
    } else if (state == 5) {
        parentCount = Knife_Comm_WirelessManager_getMaxParents(manager);
        for (i = 0; i < parentCount; i++) {
            parent = (void *)((Knife::Comm::WirelessManager *)(manager))->getScanResult(i);
            if (parent != NULL) {
                Knife_Comm_WirelessManager_reset(manager);
                while (state != 2) {
                    OS_WaitVBlankIntr();
                    Knife_Comm_WirelessManager_update(manager);
                    state = ((Knife::Comm::WirelessManager *)(manager))->getState();
                }
                Str_CopyWide(info.name, SELECTED_ENTRY.str08);
                info.bits.playerColor = 0;
                info.bits.daikaitengiri = (SELECTED_ENTRY.word00 & 2) != 0;
                info.bits.mastersword = (SELECTED_ENTRY.word00 & 1) != 0;
                info.bits.kazenosinden = (SELECTED_ENTRY.word00 & 0x200) != 0;
                info.bits.tokinoshinden = (SELECTED_ENTRY.word00 & 0x400) != 0;
                info.bits.shuurenjo = (SELECTED_ENTRY.word00 & 0x1000) != 0;
                info.bits.moriKey = SELECTED_ENTRY.b05 >> 2;
                info.bits.iceKey = SELECTED_ENTRY.b05;
                info.bits.fireKey = SELECTED_ENTRY.b05 >> 4;
                info.bits.medalValue = SELECTED_ENTRY.h06;
                info.value = SELECTED_ENTRY.w18;
                info.bits.b30 = 0;
                info.bits.stageProgress = SELECTED_ENTRY.b48;
                if (!((Knife::Comm::WirelessManager *)(manager))->connect((const Knife::Comm::ParentInfo *)parent, 0x34, &info)) {
                    SoundReq(0x40);
                } else {
                    SoundReq(0x3e);
                }
                return;
            }
        }
        if (effectState.timer == 0 && (keysPressed & 2)) {
            Knife_Comm_WirelessManager_reset(manager);
        }
    } else if (state == 8 || state == 0xb) {
        if (effectState.timer == 0 && (keysPressed & 2)) {
            Knife_Comm_WirelessManager_reset(manager);
            return;
        }
        if (ComGetStatus() & 0x40) {
            if (++effectState.frames <= 0x78) {
                return;
            }
            effectState.progress |= 0x80;
            title_machiuke_joy();
            if (playerKeys[0] & 9) {
                effectState.phase = 0;
                taskSubStep++;
                if (state == 8) {
                    Knife_Comm_WirelessManager_setEntry(manager, FALSE);
                }
                gameState.playerCount = CountBits(ComGetStatus() & 0xf);
                ComFinishNoResult();
                blendRequest.resetValue = -1;
                PaletteFade_ClearBufferFlag();
                FadeSet(3, 8);
                SoundReq(0x80040000);
            }
            playerKeys[0] = parentCount;
        } else {
            effectState.progress &= 0x7f;
            effectState.frames = parentCount;
        }
    }
}

// title_savedata (0x02053114): title screen step for the save data / player check. When the blend request is idle and
// the effect state is 2 it resets the display, finalizes the opening task and, if the players' key group nibbles
// (high nibble of each game slot's byte 4; 0xf0 = none) disagree, chains task 8.
void title_savedata(void) {
    u8 mode;
    u8 firstKey;
    u8 i;
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    comWork.send.keys = 8;
    mode = effectState.phase;
    switch (mode) {
        case 0:
        case 1:
            return;
        case 2:
            break;
        default:
            return;
    }
    DispReset();
    OpeningTaskFinalzie();
    firstKey = gameState.slots[0].unk_04 & 0xf0;
    if (firstKey == 0xf0) {
        return;
    }
    for (i = 1; i < gameState.playerCount; i++) {
        int key = gameState.slots[i].unk_04 & 0xf0;
        if (key != 0xf0 && firstKey != key) {
            Task_Chain(8);
            return;
        }
    }
}

// Title sub step after the title has timed out: after the fade, resets the display, ends the opening task and starts
// task 7.
void title_timeout(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x05000000 = 0x6739;
    mainPaletteBuffer[0] = 0x6739;
    OpeningTaskFinalzie();
    Task_Chain(7);
}

// Title sub step on leaving: after the fade, resets the display and objects and ends the opening task.
void title_back(void) {
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    *(u16 *)0x05000000 = 0x6739;
    mainPaletteBuffer[0] = 0x6739;
    ObjMoveInit();
    ObjWorkPoolClear();
    OpeningTaskFinalzie();
}

// Shows the text index as the title dialog on BG 0: removes the old one, renders the message screen, takes its
// rectangle and queues its characters.
void knife_title_dialogDisp(s32 index) {
    displayState.bg[0].scrollY = 0;
    knife_title_dialogDelete();
    titleDialogBlock.msgScrn.appWork = &KnifeApp_getInstance()->screenTokenizer;
    titleDialogBlock.msgScrn.charBase = titleDialogBuffer;
    titleDialogBlock.msgScrn.screenBuffer = (u16 *)hudTileMap[cockpitState.bufferIndex];
    MIi_CpuClear32(0, hudTileMap[0], 0x800);
    MIi_CpuClear32(0, hudTileMap[1], 0x800);
    knife_MakeMsgScreen((u16)index, titleDialogData);
    getDialogXYZWH(&paletteFade.dialogX, &paletteFade.dialogY, &paletteFade.dialogWidth, &paletteFade.dialogHeight, (u16)index, titleDialogData);
    QueueDma(0x6014800, titleDialogBuffer, 0x1780);
    CockpitRequestRedraw();
}

// Removes the title dialog: clears its rectangle of the tile map and its characters.
void knife_title_dialogDelete(void) {
    u8 *tileMap = hudTileMap[cockpitState.bufferIndex];
    s32 height = paletteFade.dialogHeight;
    u32 row;
    u32 col;
    for (row = 0; row < height; row++) {
        for (col = 0; col < paletteFade.dialogWidth; col++) {
            *(u16 *)(tileMap + ((paletteFade.dialogX + col) + ((paletteFade.dialogY + row) << 5)) * 2) = 0;
        }
    }
    if (height != 0 || paletteFade.dialogWidth != 0) {
        MIi_CpuClear32(0, titleDialogBuffer, 0x1780);
        QueueDma(0x6014800, titleDialogBuffer, 0x1780);
        CockpitRequestRedraw();
    }
    paletteFade.dialogHeight = 0;
    paletteFade.dialogWidth = 0;
    displayState.bg[0].scrollY = 0;
}
