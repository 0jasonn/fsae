#include "engine/player.h"
#include "engine/functions.h"
#include "engine/disp_reset.h"
#include "engine/misc.h"
#include "game/scene.h"
#include "global.h"
#include "types.h"
#include "ui/stagesel.h"
#include "engine/palette_buff.h"
#include "sdk/mi/mi_memory.h"
#include "engine/local_player_index.h"
#include "knife/app/knife_app.h"
#include "ui/stagesel_common.h"
#include "engine/task_state.h"
#include "sdk/mi/mi_uncompress.h"
#include "knife/comm/commframe_sync.h"
#include "engine/obj_move_func.h"
#include "engine/map_state.h"
#include "engine/display_state.h"
#include "engine/blend_request.h"
#include "engine/irq.h"
#include "knife/comm/singleplay_init.h"
#include "actor/object/zeldafade.h"
#include "actor/object/ss.h"
#include "knife/comm/commupdatejoy.h"
#include "engine/effect_state.h"
#include "sdk/gx/g2.h"
#include "knife/comm/wireless_manager.h"
#include "knife/comm/wireless_manager_methods.h"
#include "engine/multisio_save.h"
#include "game/fs_api.h"

// Stage select screen: the dialogs and the pause, the steps of the screen (set-up, demo of the cleared keys, sky stage,
// cursor, exit, the memories and training sequences), the scroll with its shake and the save of a player.

extern s16 data_021349e6;

void stagesel_init0(void);
void stagesel_init(void);
void stagesel_demo(void);
void stagesel_tenku(void);
void stagesel_exit(void);
void stagesel_message(void);
void stagesel_dialog(void);
void ssel_pause_return_to_title(void);

static u8 sselStageNos[] = {0, 3, 0, 1, 5, 6, 2}; // stage of each cursor position
// Handlers by taskStep
static VoidFunc sselStateHandlers[] = {
    stagesel_init0, stagesel_init, stagesel_demo, stagesel_tenku, stagesel_move, stagesel_exit,
    stagesel_omoide, stagesel_syuren, stagesel_message, stagesel_dialog, ssel_pause_return_to_title,
};
// Message screens of the stage select dialog and of the pause dialog
static KnifeMsgScrn sselDialogMsgScrn = {
    (u16 *)0x06000000, (u8 *)0x06010020, {0}, 0, 0, 5, 0x11, 0, 1, 1, 0xf, {6, 0, 0}, 0xf0,
};
static KnifeMsgScrn sselPauseMsgScrn = {
    NULL, (u8 *)0x06010020, {0}, 0, 0, 5, 0x11, 0, 0, 2, 0xf, {6, 0, 0}, 0xf0,
};
// Graphics of the stage select characters, (source address, size) pairs; effect_char_load sets the sources of 0, 1,
// 3 and 5
static u32 sselCharDmaList[] = {
    0, 0x2000, 0, 0x4000, (u32)data_02140fa0, 0x4000, 0, 0x4000,
    (u32)data_02150fa0, 0x4000, 0, 0x4000, (u32)data_02148fa0, 0x800,
};
static u8 sselTutorialActive; // nonzero while the tutorial save dialog runs
static u8 sselClosing;        // set by the pause when the session is closed
static u8 sselTutorialTimer;  // frames left before the tutorial save dialog closes
static u16 sselWhiteOutCounter;
// Dialogs: layout, message and sound effect
static const SselDialogRow sselDialogRows[] = {
    {0x17, 0x89b, 0x3e}, {0x17, 0x89c, 0x3e}, {0x17, 0x89d, 0x3e}, {0x17, 0x898, 0x3e},
    {0x17, 0x8a1, 0x3e}, {0x17, 0x89a, 0x3e}, {0x17, 0x7ec, 0x3e}, {0x17, 0x7ed, 0x3e},
    {0x17, 0x89e, 0x3e}, {0x17, 0x89f, 0x3e}, {0x17, 0x8a0, 0x3e}, {7, 0x7dc, 0x3e},
};
static Entity *sselCursor;
static s32 sselCharScrDelay;
static Entity *sselPleaseWait;
static u32 sselShakeTimer;
static Entity *sselWindowObj1; // created for the demo of the cleared keys, like sselWindowObj0
static Entity *sselWindowObj0;
static u32 sselLoadFlags; // bit 0: the character graphics pointers are set up
static KnifeSelectDialog sselPauseDialog; // selection dialog of the stage select pause

// stagesel_dialogDisp, 0x0207822c: shows message `index` of the stage select dialog: points the dialog parameters at
// the message screen, copies the default message screen description, sets the palette entries of the layout kind (the
// layout's high bits) and builds the message screen; then plays the sound of the entry.
void stagesel_dialogDisp(u8 index, u32 unused) {
    KnifeMsgScrn msgScreen;
    u16 *palette;

    sselDialogMsgScrn.charInfo = 0x1001;
    sselDialogMsgScrn.screenBuffer = (u16 *)0x06000000;
    sselDialogMsgScrn.appWork = &KnifeApp_getInstance()->screenTokenizer;
    MI_CpuCopy(&sselDialogMsgScrn, &msgScreen, sizeof(msgScreen));
    msgScreen.styleFlags = 0x17;
    msgScreen.unk_0c = 0;
    palette = (u16 *)0x05000000;
    switch (sselDialogRows[index].layout >> 4) {
    case 0:
        palette[0x11] = 0xcd0;
        palette[0x12] = 0xcd6;
        palette[0x13] = 0xcfc;
        palette[0x14] = 0xd1f;
        palette[0x15] = 0x2f1f;
        break;
    case 1:
        palette[0x11] = 0x4863;
        palette[0x12] = 0x6524;
        palette[0x13] = 0x7e44;
        palette[0x14] = 0x7f25;
        palette[0x15] = 0x7fb5;
        break;
    case 2:
        palette[0x11] = 0xdc3;
        palette[0x12] = 0xec9;
        palette[0x13] = 0xf6c;
        palette[0x14] = 0xfac;
        palette[0x15] = 0x4ff8;
        break;
    }
    palette[0x1e] = 0x7fff;
    palette[0x1f] = 0xc63;
    knife_MakeMsgScreen(sselDialogRows[index].msgIndex, &msgScreen);
    SoundReq(sselDialogRows[index].sfxId);
}

// Closes the stage select dialog: stops the dialog sound and loads the stage select screen data again
void stagesel_dialogDelete(void) {
    if (effectState.dialogSound != 0) {
        effectState.dialogSound = 0;
        SoundReq(0x80050000);
    }
    effectState.dialogShown = 0;
    stagesel_loadsel(0x1c0, 0);
}

// Shows the pause dialog (index, mode value) on the stage select screen
void ssel_pause_dialogDisp(u32 index, s32 unused, u8 value) {
    u16 layoutBase;
    u16 *palette;

    MI_CpuFill(pauseDialogBuffer, 0, 0x800);
    sselPauseMsgScrn.charInfo = 0x1091;
    sselPauseMsgScrn.screenBuffer = (u16 *)pauseDialogBuffer;
    sselPauseMsgScrn.appWork = &KnifeApp_getInstance()->screenTokenizer;
    sselPauseMsgScrn.styleFlags = 0x17;
    layoutBase = 0xe5f;
    sselPauseMsgScrn.unk_0c = 0;
    palette = (u16 *)0x05000000;
    palette[0x46] = layoutBase;
    palette[0x47] = layoutBase + 0xa0;
    palette[0x48] = layoutBase + 0x140;
    palette[0x4f] = layoutBase - 0x1fc;
    Knife_Message_selectionDialog_initWithMsgScrn(&sselPauseDialog, &sselPauseMsgScrn);
    sselPauseDialog.highlightPalette = 4;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0 && localPlayerIndex != 0) {
        Knife_Message_selectionDialog_setVisible(&sselPauseDialog, 0);
    } else {
        Knife_Message_selectionDialog_setVisible(&sselPauseDialog, 1);
    }
    Knife_Message_selectionDialog_doModal(&sselPauseDialog, (u16)index, unused, value, 0);
}

// ssel_pause_dialogUpdate, 0x020784d8: copies the rows 4..0x15 (columns 1..0x1e) of the pause dialog buffer into the
// BG0 tile map.
int ssel_pause_dialogUpdate(void) {
    u16 *src = (u16 *)pauseDialogBuffer;
    u32 row;
    u32 col;
    u16 *dst = (u16 *)0x06000000;
    for (row = 4; row < 0x16; row++) {
        for (col = 1; col < 0x1f; col++) {
            dst[row * 0x20 + col] = src[row * 0x20 + col];
        }
    }
    return 0;
}

// StageSelTask (0x0207852c): runs the state handler, then sets the colour byte of the cell entries of each player
// from the flag bit that player sends
#pragma opt_propagation off
void StageSelTask(void) {
    u8 *obj;
    int n;
    u8 *app;

    sselStateHandlers[taskStep]();
    if (taskStep >= 6 && taskStep <= 8) {
        comWork.send.stageFlag = 1;
    }
    app = sselCellBlock;
    n = gameState.playerCount - 2;
    if (n < 0) {
        n = 0;
    }
    u8 *block = app + *(u32 *)(app + 0x1a8);
    obj = app + *(u32 *)(block + (n + 0x34) * 4);
    u8 colors[4] = {2, 0, 1, 5};
    obj[0x14] = colors[comWork.recv[1].bits.playerColor] | 0x80;
    if (n == 1) {
        obj[0x2d] = colors[comWork.recv[2].bits.playerColor] | 0x80;
    }
    if (n == 2) {
        obj[0x2d] = colors[comWork.recv[2].bits.playerColor] | 0x80;
        obj[0x32] = colors[comWork.recv[3].bits.playerColor] | 0x80;
    }
}
#pragma opt_propagation reset

// Request block of the stage select resource loader: resource id, VRAM destination and an unused word.
typedef struct SselLoadRequest {
    u32 resourceId;
    u32 dstAddr;
    u32 unused;
} SselLoadRequest;

// stagesel_loadsel (0x02078638): decompresses an LZ16 resource of the Zelda archive into the BG VRAM at 0x06000000 +
// mode.
void stagesel_loadsel(u16 index, int mode) {
    s32 size;
    SselLoadRequest request = {0, 0, 0};
    request.resourceId = (index & 0x80ffffff) | 0x0a000000;
    request.dstAddr = mode + 0x6000000;
    void *data = KnifeApp_getZeldaResource_08dde0(KnifeApp_getInstance(), &size, request.resourceId & 0xffffff);
    MI_UncompressLZ16(data, (void *)request.dstAddr);
}

// stagesel_init0, 0x0207868c. Stage select setup, run once per frame by the state in taskSubStep:
// 0 loads the graphics, 1 waits for the wireless check, 2 waits for the partner and sets their player flags.
void stagesel_init0(void) {
    switch (taskSubStep) {
    case 0: {
        u16 loadIndex = 0x14;
        DispReset();
        CgLoad(0xf);
        DataLoad(loadIndex);
        sselCharScrDelay = loadIndex - 0x15;
        ssel_char_scr(KnifeApp_getInstance()->stageCursor);
        SetCgColor(0, 0x6739);
        ObjWorkPoolClear();
        ObjMoveInit();
        MessageInitialize();
        taskSubStep++;
        sselPleaseWait = 0;
        sselShakeTimer = 0;
        effectState.timer = 0xa;
        effectState.messageIndex = 0;
        sselTutorialActive = 0;
        sselTutorialTimer = 0;
        ComRequest(4);
        if (subTaskId == 5) {
            return;
        }
        ChangeSubTask(5);
        return;
    }
    case 1: {
        if (WXC_GetStateCode() != 1) {
            return;
        }
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
            u8 next = taskSubStep + 1;
            effectState.timer = 0;
            taskSubStep = next;
            ComRequest(5);
        } else {
            taskSubStep = 0;
            taskStep++;
        }
        return;
    }
    case 2: {
        int i;
        u16 timer;
        u8 partnerCount;
        if (CommFrameSync() == 0) {
            return;
        }
        if ((gameState.slots[localPlayerIndex].flags & 0x1000) != 0) {
            comWork.send.stageFlag = 1;
        }
        for (i = 0; i < gameState.playerCount; i++) {
            if (comWork.recv[i].stageFlag == 1) {
                gameState.slots[i].flags |= 0x1000;
            }
        }
        timer = effectState.timer;
        effectState.timer = timer + 1;
        if (timer <= 8) {
            return;
        }
        partnerCount = taskStep;
        effectState.timer = 0;
        taskStep = partnerCount + 1;
        taskSubStep = 0;
        return;
    }
    }
}

// Sets up the stage select screen once no fade runs: backgrounds, palette colours, map objects, sounds, the single play
// manager and the number of keys cleared.
void stagesel_init(void) {
    u16 *palette;
    if (blendRequest.blendEnabled != 0) {
        return;
    }
    DispReset();
    SetCgColor(0, 0x6739);
    displayState.displayFlags = 0x1d40;
    displayState.bg[0].cnt = 0x10;
    displayState.bg[1].cnt = 0x209;
    displayState.bg[2].cnt = 0x40a;
    displayState.bg[3].cnt = 0x60b;
    effectState.tenkuScroll = 0x60;
    displayState.bg[1].scrollX = -effectState.tenkuScroll;
    displayState.bg[0].scrollX = 0;
    displayState.bg[3].scrollX = 0xfff8;
    displayState.bg[2].scrollX = displayState.bg[3].scrollX;
    displayState.bg[0].scrollY = 0;
    displayState.bg[3].scrollY = 0xfff8;
    displayState.bg[2].scrollY = displayState.bg[3].scrollY;
    displayState.bg[1].scrollY = displayState.bg[3].scrollY;
    mapState.scrollY = -8;
    mapState.scrollX = mapState.scrollY;
    sselWindowObj0 = 0;
    sselWindowObj1 = 0;
    sselCursor = 0;
    displayState.blendCnt = 0x3fbf;
    displayState.blendAlpha = 0x70c;
    ZeldaFadeSet(0, 1);
    GetSetWork(0x46, 0, 0);
    GetSetWork(0x46, 1, 0);
    objMoveFunc();
    DrawEntities();
    taskStep++;
    effectState.timer = 0x6a;
    effectState.scrollWork = 8;
    frameState.unk_05 = 1;
    sselClosing = 0;
    effectState.stepIndex = ClearKeyCheck();
    effectState.fadeActive = effectState.stepIndex != 0 ? 6 : 5;
    gameState.difficulty = 0;
    soundReqBlocked = 0;
    SoundInit();
    SoundReq(0x80010000);
    SoundReq(0x58);
    Knife_Single_SinglePlay_GetInstance();
    Knife_Single_SinglePlay_Initialize();
    palette = (u16 *)0x05000000;
    palette[0x11] = 0x4863;
    palette[0x12] = 0x6524;
    palette[0x13] = 0x7e44;
    palette[0x14] = 0x7f25;
    palette[0x15] = 0x7fb5;
    palette[0x1e] = 0x7fff;
    palette[0x1f] = 0xc63;
}

// Loads the screen data for stage index, in the variant that matches bits 0x800 and 0x8000 of the local player's slot
// flags.
void ssel_char_scr(u8 index) {
    u32 flags;
    switch (index) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 6:
    generic:
        flags = gameState.slots[localPlayerIndex].flags;
        if ((flags & 0x800) == 0 && (flags & 0x8000) == 0) {
            stagesel_loadsel(0x1c4, 0x2000);
        } else if ((flags & 0x800) != 0 && (flags & 0x8000) == 0) {
            stagesel_loadsel(0x1c5, 0x2000);
        } else if ((flags & 0x800) == 0 && (flags & 0x8000) != 0) {
            stagesel_loadsel(0x1c7, 0x2000);
        } else if ((flags & 0x800) != 0 && (flags & 0x8000) != 0) {
            stagesel_loadsel(0x1c8, 0x2000);
        }
        break;
    case 4:
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0 && localPlayerIndex != 0) {
            u32 f4 = gameState.slots[localPlayerIndex].flags;
            if ((f4 & 0x800) == 0 && (f4 & 0x8000) == 0) {
                stagesel_loadsel(0x1c4, 0x2000);
            } else if ((f4 & 0x800) != 0 && (f4 & 0x8000) == 0) {
                stagesel_loadsel(0x1c6, 0x2000);
            } else if ((f4 & 0x800) == 0 && (f4 & 0x8000) != 0) {
                stagesel_loadsel(0x1c7, 0x2000);
            } else if ((f4 & 0x800) != 0 && (f4 & 0x8000) != 0) {
                stagesel_loadsel(0x1c9, 0x2000);
            }
        } else {
            flags = gameState.slots[localPlayerIndex].flags;
            if ((flags & 0x8000) == 0) {
                stagesel_loadsel(0x1c6, 0x2000);
            } else {
                stagesel_loadsel(0x1c9, 0x2000);
            }
        }
        break;
    case 5:
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0 && localPlayerIndex != 0) {
            goto generic;
        }
        flags = gameState.slots[localPlayerIndex].flags;
        if ((flags & 0x800) == 0) {
            stagesel_loadsel(0x1c7, 0x2000);
        } else {
            stagesel_loadsel(0x1c8, 0x2000);
        }
        break;
    }
}

// effect_char_load, 0x02078c80. Loads the graphics of stage select character index (first call sets up the
// buffer pointers), then creates the character's stage select objects and plays its sound unless mode is nonzero.
void effect_char_load(u8 index, int mode) {
    if ((sselLoadFlags & 1) == 0) {
        sselCharDmaList[0] = (u32)data_02148fa0 + 0x2000;
        sselCharDmaList[2] = (u32)data_02140fa0 + 0x4000;
        sselCharDmaList[6] = (u32)data_02148fa0 + 0x4000;
        sselCharDmaList[10] = (u32)data_02150fa0 + 0x4000;
        sselLoadFlags |= 1;
    }
    QueueDma(0x6404000, (void *)sselCharDmaList[index * 2], (u16)sselCharDmaList[index * 2 + 1]);
    if (mode == 0) {
        SoundReq(0x80020000);
    }
    switch (index) {
    case 0:
        ssel_char_scr(index);
        GetSetWork(0x46, 8, index);
        GetSetWork(0x46, 9, index);
        if (mode == 0) {
            SoundReq(0x1b8);
        }
        return;
    case 1: {
        u8 part = 0x13;
        ssel_char_scr(index);
        GetSetWork(0x46, 0xa, index);
        GetSetWork(0x46, 0xe, index);
        GetSetWork(0x46, part, index);
        if (mode == 0) {
            SoundReq(0x1c8 - part);
        }
        return;
    }
    case 2:
        ssel_char_scr(index);
        GetSetWork(0x46, 0xc, index);
        GetSetWork(0x46, 0x10, index);
        if (mode == 0) {
            SoundReq(0x1b4);
        }
        return;
    case 3: {
        u8 part = 0x12;
        ssel_char_scr(index);
        GetSetWork(0x46, 0xd, index);
        GetSetWork(0x46, 0xf, index);
        GetSetWork(0x46, part, index);
        if (mode == 0) {
            SoundReq(part + 0x1a4);
        }
        return;
    }
    case 4:
        if ((gameState.slots[localPlayerIndex].flags & 0x800) != 0) {
            sselCharScrDelay = 0;
            GetSetWork(0x46, 0x16, index);
            GetSetWork(0x46, 0x21, 0);
        }
        if (mode == 0) {
            SoundReq(0x1ea);
        }
        return;
    case 5:
        ssel_char_scr(index);
        if ((gameState.slots[localPlayerIndex].flags & 0x8000) != 0) {
            GetSetWork(0x46, 0x17, index);
            GetSetWork(0x46, 0x21, 1);
        }
        if (mode == 0) {
            SoundReq((Random() & 3) + 0x1b4);
        }
        return;
    case 6: {
        u8 part = 0x21;
        ssel_char_scr(index);
        GetSetWork(0x46, 0x11, index);
        GetSetWork(0x46, part, 2);
        if (mode == 0) {
            SoundReq(0x1d8 - part);
        }
        return;
    }
    }
}

// Starts the stage select screen for mode: loads the character effect, creates the cursor work and the please wait
void start_select(int mode) {
    Entity *cursor;

    effect_char_load(KnifeApp_getInstance()->stageCursor, mode);
    GetSetWork(0x46, 6, KnifeApp_getInstance()->stageCursor);
    cursor = GetSetWork(0x46, 7, 0);
    mapState.target = cursor;
    sselCursor = cursor;
    taskSubStep = 0;
    taskStep = 4;
    if (localPlayerIndex != 0) {
        set_please_wait();
    } else {
        del_please_wait();
    }
}

// Shows the please wait message object (once) with the three waiting text sprites
void set_please_wait(void) {
    Entity *work;

    if (sselPleaseWait != 0) {
        return;
    }
    work = GetSetWork(0x46, 5, 0);
    sselPleaseWait = work;
    work->x.HALF.HI = 0x78;
    sselPleaseWait->y.HALF.HI = 0x50;
    sselPleaseWait->spriteIndex = 0x4e;
    sselPleaseWait->spriteSettings.palette = 0;
}

// Removes the please wait message object, if one is shown
void del_please_wait(void) {
    if (sselPleaseWait == 0) {
        return;
    }
    PutObjWork(sselPleaseWait);
    sselPleaseWait = 0;
}

// After a wait: when keys are cleared, sets up the windows and objects of their demo (step 3), otherwise starts the
// selection.
void stagesel_demo(void) {
    effectState.timer--;
    if (effectState.timer == 0) {
        ZeldaFadeFinish();
        if (effectState.stepIndex != 0) {
            displayState.displayFlags |= 0x4200;
            displayState.winIn = 0x3d3f;
            displayState.winOut = 0x3f;
            displayState.win1H = 0x78;
            displayState.win1V = 0xa0;
            sselWindowObj0 = GetSetWork(0x46, 2, 0);
            sselWindowObj1 = GetSetWork(0x46, 3, 0);
            mapState.target = GetSetWork(0x46, 4, 0);
            effectState.timer = 0x1e;
            taskStep = 3;
        } else {
            ComRequest(5);
            start_select(0);
        }
    }
    objMoveFunc();
    DrawEntities();
}

// Stage select step that brings in the sky stage (tenku = sky): waits, scrolls it in, then the first time goes to the
// message step, later straight to the selection. The scroll decrement goes through a pointer local with an (s16 *)
// cast; the direct form swaps the address and value registers.
void stagesel_tenku(void) {
    switch (taskSubStep) {
    case 0:
        if (--effectState.timer == 0) {
            u8 i;
            u32 count = gameState.playerCount;
            for (i = 0; i < count; i++) {
                if ((*(u32 *)((u8 *)&gameState + localPlayerIndex * 8 + 0x28) & 8) == 0) {
                    break;
                }
            }
            if (i != count) {
                SoundReq(0x20);
            }
            taskSubStep++;
        }
        break;
    case 1:
        if (effectState.tenkuScroll > 0) {
            s16 *scrollPtr = (s16 *)&data_021349e6;
            *scrollPtr -= 4;
        } else {
            effectState.tenkuScroll = 0;
            displayState.displayFlags &= 0xbfff;
            taskSubStep++;
            effectState.timer = 0x1e;
        }
        break;
    case 2:
        if (--effectState.timer == 0) {
            if ((gameState.slots[localPlayerIndex].flags & 0x400000) == 0) {
                effectState.timer = 0;
                taskSubStep = 0;
                effectState.messageIndex = 0;
                taskStep = 8;
                gameState.slots[localPlayerIndex].flags |= 0x400000;
                ComRequest(5);
            } else {
                ComRequest(5);
                start_select(0);
                return;
            }
        }
        break;
    case 3:
        if (--effectState.timer == 0) {
            ComRequest(5);
            start_select(0);
            return;
        }
        break;
    }
    stagesel_scroll();
    objMoveFunc();
    DrawEntities();
}

// stagesel_move, 0x02079370: per-frame step of the stage select. Opens the pause dialog and the pending demo messages,
// moves the cursor between the stages with the keys and starts the chosen stage.
void stagesel_move(void) {
    s32 dir;
    u32 keys;
    u32 down;
    u32 up;
    s32 prev;
    s32 wait;
    int i;

    if (CommFrameSync() == 0) {
        return;
    }
    CommUpdateJoy();
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        for (i = 0; i < gameState.playerCount; i++) {
            if (comWork.recv[i].stageFlag == 1) {
                effectState.scrollWork = 8;
                set_please_wait();
                stagesel_scroll();
                objMoveFunc();
                DrawEntities();
                CommFrameUpdate();
                return;
            }
        }
        if (localPlayerIndex == 0) {
            del_please_wait();
        }
    }
    if (playerKeys[0] & 8) {
        SoundReq(0x3e);
        ssel_pause_dialogDisp(0x901, 6, 0);
        stagesel_scroll();
        objMoveFunc();
        DrawEntities();
        CommFrameUpdate();
        taskStep = 9;
        taskSubStep = 0;
        ssel_char_scr(KNIFE_CURSOR_INDEX());
        return;
    }
    if (!(gameState.slots[localPlayerIndex].flags & 0x100000) && (gameState.slots[localPlayerIndex].flags & 0x40000)) {
        effectState.timer = 0;
        taskSubStep = 0;
        effectState.messageIndex = 3;
        taskStep = 8;
        gameState.slots[localPlayerIndex].flags |= 0x100000;
        CommFrameUpdate();
        return;
    }
    if (!(gameState.slots[localPlayerIndex].flags & 0x200000) && (gameState.slots[localPlayerIndex].flags & 0x80000)) {
        effectState.timer = 0;
        taskSubStep = 0;
        effectState.messageIndex = 3;
        taskStep = 8;
        gameState.slots[localPlayerIndex].flags |= 0x200000;
        CommFrameUpdate();
        return;
    }
    if (!(gameState.slots[localPlayerIndex].flags & 0x10000) && (gameState.slots[localPlayerIndex].flags & 0x2000)) {
        effectState.timer = 0;
        taskSubStep = 0;
        effectState.messageIndex = 4;
        taskStep = 8;
        gameState.slots[localPlayerIndex].flags |= 0x10000;
        CommFrameUpdate();
        return;
    }
    if (!(gameState.slots[localPlayerIndex].flags & 0x20000) && (gameState.slots[localPlayerIndex].flags & 0x4000)) {
        effectState.timer = 0;
        taskSubStep = 0;
        effectState.messageIndex = 4;
        taskStep = 8;
        gameState.slots[localPlayerIndex].flags |= 0x20000;
        CommFrameUpdate();
        return;
    }
    if (!(gameState.slots[localPlayerIndex].flags & 0x10) && (gameState.slots[localPlayerIndex].flags & 1)) {
        effectState.timer = 0;
        taskSubStep = 0;
        effectState.messageIndex = 6;
        taskStep = 8;
        gameState.slots[localPlayerIndex].flags |= 0x10;
        CommFrameUpdate();
        return;
    }
    if (!(gameState.slots[localPlayerIndex].flags & 0x20) && (gameState.slots[localPlayerIndex].flags & 2)) {
        effectState.timer = 0;
        taskSubStep = 0;
        effectState.messageIndex = 7;
        taskStep = 8;
        gameState.slots[localPlayerIndex].flags |= 0x20;
        CommFrameUpdate();
        return;
    }
    if (!(gameState.slots[localPlayerIndex].flags & 0x800) && (gameState.slots[localPlayerIndex].flags & 0x400)) {
        ObjMoveInit();
        ObjWorkPoolClear();
        effectState.timer = 0;
        taskSubStep = 0;
        effectState.messageIndex = 0;
        taskStep = 6;
        gameState.slots[localPlayerIndex].flags |= 0xc00;
        QueueDma(0x06404000, data_02150fa0, 0x4000);
        CommFrameUpdate();
        return;
    }
    if (!(gameState.slots[localPlayerIndex].flags & 0x8000) && (gameState.slots[localPlayerIndex].flags & 0x1000)) {
        ObjMoveInit();
        ObjWorkPoolClear();
        effectState.timer = 0;
        taskSubStep = 0;
        effectState.messageIndex = 0;
        taskStep = 7;
        QueueDma(0x06404000, ((u8 (*)[0x4000])data_02150fa0)[1], 0x4000);
        gameState.slots[localPlayerIndex].flags |= 0x9000;
        CommFrameUpdate();
        return;
    }
    if ((wait = effectState.scrollWork) != 0) {
        effectState.scrollWork = wait - 1;
    } else {
        if (sselCharScrDelay != -1) {
            if (++sselCharScrDelay == 0xc) {
                ssel_char_scr(KNIFE_CURSOR_INDEX());
                sselCharScrDelay = -1;
            }
        }
        prev = (s8)KnifeApp_getInstance()->stageCursor;
        dir = -1;
        if (ObjAnimMoveLine(sselCursor)) {
            keys = playerKeys[0];
            if ((up = keys & 0x40) && (keys & 0x10)) {
                dir = 1;
            } else if ((down = keys & 0x80) && (keys & 0x10)) {
                dir = 3;
            } else if (down && (keys & 0x20)) {
                dir = 5;
            } else if (up && (keys & 0x20)) {
                dir = 7;
            } else if (up) {
                dir = 0;
            } else if (keys & 0x10) {
                dir = 2;
            } else if (down) {
                dir = 4;
            } else if (keys & 0x20) {
                dir = 6;
            }
        }
        switch (KNIFE_CURSOR_INDEX()) {
        case 0:
            switch (dir) {
            case 0:
                if (gameState.slots[0].flags & 0x1000) {
                    KNIFE_CURSOR_INDEX() = 5;
                } else if (effectState.stepIndex != 0) {
                    KNIFE_CURSOR_INDEX() = 6;
                } else {
                    KNIFE_CURSOR_INDEX() = 1;
                }
                break;
            case 6:
            case 7:
                KNIFE_CURSOR_INDEX() = 1;
                break;
            }
            break;
        case 1:
            switch (dir) {
            case 0:
                KNIFE_CURSOR_INDEX() = 3;
                break;
            case 6:
                if (gameState.slots[0].flags & 0x400) {
                    KNIFE_CURSOR_INDEX() = 4;
                } else {
                    KNIFE_CURSOR_INDEX() = 2;
                }
                break;
            case 1:
                if (gameState.slots[0].flags & 0x1000) {
                    KNIFE_CURSOR_INDEX() = 5;
                } else if (effectState.stepIndex != 0) {
                    KNIFE_CURSOR_INDEX() = 6;
                }
                break;
            case 2:
                if (gameState.slots[0].flags & 0x1000) {
                    KNIFE_CURSOR_INDEX() = 5;
                } else {
                    KNIFE_CURSOR_INDEX() = 0;
                }
                break;
            case 3:
            case 4:
                KNIFE_CURSOR_INDEX() = 0;
                break;
            }
            break;
        case 2:
            switch (dir) {
            case 0:
                KNIFE_CURSOR_INDEX() = 3;
                break;
            case 1:
            case 2:
                if (gameState.slots[0].flags & 0x400) {
                    KNIFE_CURSOR_INDEX() = 4;
                } else {
                    KNIFE_CURSOR_INDEX() = 1;
                }
                break;
            }
            break;
        case 3:
            switch (dir) {
            case 2:
                if (effectState.stepIndex != 0) {
                    KNIFE_CURSOR_INDEX() = 6;
                } else if (gameState.slots[0].flags & 0x400) {
                    KNIFE_CURSOR_INDEX() = 4;
                } else {
                    KNIFE_CURSOR_INDEX() = 1;
                }
                break;
            case 3:
                if (gameState.slots[0].flags & 0x400) {
                    KNIFE_CURSOR_INDEX() = 4;
                } else {
                    KNIFE_CURSOR_INDEX() = 1;
                }
                break;
            case 4:
            case 5:
            case 6:
                KNIFE_CURSOR_INDEX() = 2;
                break;
            }
            break;
        case 4:
            switch (dir) {
            case 0:
                KNIFE_CURSOR_INDEX() = 3;
                break;
            case 1:
                if (effectState.stepIndex != 0) {
                    KNIFE_CURSOR_INDEX() = 6;
                }
                break;
            case 2:
            case 3:
            case 4:
                KNIFE_CURSOR_INDEX() = 1;
                break;
            case 6:
                KNIFE_CURSOR_INDEX() = 2;
                break;
            }
            break;
        case 5:
            switch (dir) {
            case 0:
                if (effectState.stepIndex != 0) {
                    KNIFE_CURSOR_INDEX() = 6;
                } else {
                    KNIFE_CURSOR_INDEX() = 3;
                }
                break;
            case 4:
                KNIFE_CURSOR_INDEX() = 0;
                break;
            case 6:
                KNIFE_CURSOR_INDEX() = 1;
                break;
            }
            break;
        case 6:
            switch (dir) {
            case 6:
                KNIFE_CURSOR_INDEX() = 3;
                break;
            case 4:
                if (gameState.slots[0].flags & 0x1000) {
                    KNIFE_CURSOR_INDEX() = 5;
                } else {
                    KNIFE_CURSOR_INDEX() = 0;
                }
                break;
            case 5:
                KNIFE_CURSOR_INDEX() = 1;
                break;
            }
            break;
        }
        if (!KnifeApp_isWirelessMode(KnifeApp_getInstance()) && !(gameState.slots[0].flags & 0x100)) {
            KNIFE_CURSOR_INDEX() = 0;
        } else if (prev != KNIFE_CURSOR_INDEX()) {
            effect_char_load(KNIFE_CURSOR_INDEX(), 0);
            SoundReq(0x3d);
        }
        if ((playerKeys[0] & 1) && (s8)sselTutorialActive == 0) {
            data_02134900 = 0;
            if (stagesel_save_tutorial() == 0) {
                SoundReq(0x80010000);
                SoundReq(0x3e);
                SoundReq(0x4d);
                displayState.blendCnt = 0x3fff;
                ZeldaFadeFinish();
                ZeldaFadeSet(mapState.target, 0);
                taskStep++;
                ComRequest(5);
            }
        }
        stagesel_save_tutorial_update();
    }
    stagesel_scroll();
    objMoveFunc();
    DrawEntities();
    CommFrameUpdate();
}

// stagesel_save_tutorial, 0x02079b74: the first time the first player leaves the tutorial in single player, marks the
// tutorial as done and saves. When the save fails the dialog 0xb is shown for 0x78 frames and the mark is taken back.
int stagesel_save_tutorial(void) {
    int result = 0;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0 && KnifeApp_getInstance()->stageCursor == 0 &&
        (gameState.slots[0].flags & 0x100) == 0) {
        gameState.slots[0].flags |= 0x100;
        data_02134900 = 1;
        result = stagesel_save(0);
        if (result == 0) {
            return result;
        }
        if ((u32)(result - 3) <= 1) {
            Task_Chain(0xb);
        } else {
            stagesel_dialogDisp(0xb, 0);
            sselTutorialActive = 1;
            sselTutorialTimer = 0x78;
            gameState.slots[0].flags &= ~0x100;
        }
    }
    return result;
}

// Counts down the tutorial save dialog and, when it ends, closes the dialog and starts the next phase
void stagesel_save_tutorial_update(void) {
    if ((s8)sselTutorialActive == 0) {
        return;
    }
    sselTutorialTimer = (u8)((s8)sselTutorialTimer - 1);
    if ((s8)sselTutorialTimer != 0) {
        return;
    }
    stagesel_dialogDelete();
    SoundReq(0x80010000);
    SoundReq(0x3e);
    SoundReq(0x4d);
    displayState.blendCnt = 0x3fff;
    ZeldaFadeFinish();
    ZeldaFadeSet(mapState.target, 0);
    taskStep++;
    ComRequest(5);
}

// stagesel_exit, 0x02079cc0. Stage select frame while the exit fade runs: once the fade has finished the scene is
// reset, the game mode and the player-count flag are taken from the cursor's stage and the next task is chained.
void stagesel_exit(void) {
    u8 zero;

    if (CommFrameSync() == 0) {
        return;
    }
    CommUpdateJoy();
    if (ZeldaFadeFlagGet() != 0) {
        DispReset();
        zero = 0;
        *(u16 *)0x05000000 = zero;
        mainPaletteBuffer[0] = zero;
        ObjMoveInit();
        ObjWorkPoolClear();
        ComFinishNoResult();
        ZeldaFadeFinish();
        *(u16 *)0x05000000 = zero;
        mainPaletteBuffer[0] = zero;
        gameState.stageNo = sselStageNos[KnifeApp_getInstance()->stageCursor];
        if (KnifeApp_getInstance()->stageCursor == 0) {
            zero = 1;
        }
        gameState.active = zero;
        if (gameState.stageNo == 2 && effectState.stepIndex >= 1) {
            Task_Chain(3);
        } else if ((u8)(gameState.stageNo + 0xfb) <= 1) {
            Task_Chain(3);
        } else {
            Task_Chain(2);
        }
        if (taskId != 3) {
            ChangeSubTask(6);
        }
    }
    stagesel_scroll();
    objMoveFunc();
    DrawEntities();
    CommFrameUpdate();
}

// stagesel_omoide, 0x02079dcc. Stage select frame of the "memories" (omoide) sequence: loads its pictures, builds the
// scene object by object, blends it in and shows the closing dialog.
void stagesel_omoide(void) {
    if (CommFrameSync() == 0) {
        return;
    }
    CommUpdateJoy();
    comWork.send.stageFlag = 1;
    del_please_wait();
    switch (taskSubStep) {
    case 0:
        if (effectState.timer == 0) {
            SoundReq(0x80020000);
            SoundReq(0x22b);
        }
        if (gameState.slots[localPlayerIndex].flags & 0x8000) {
            stagesel_loadsel(0x1c7, 0x2000);
        } else {
            stagesel_loadsel(0x1c4, 0x2000);
        }
        effectState.messageIndex++;
        if (effectState.messageIndex > 2) {
            effectState.messageIndex = 0;
            effectState.timer++;
        }
        if (effectState.timer > 7) {
            GetSetWork(0x46, 0x1a, 0);
            effectState.timer = 0;
            effectState.messageIndex = 0;
            taskSubStep++;
        }
        break;
    case 1:
        effectState.timer++;
        if (effectState.timer == 0x1e) {
            effectState.timer = 0;
            taskSubStep++;
        }
        break;
    case 2:
        effectState.timer++;
        if (effectState.timer == 0x1e) {
            effectState.timer = 0;
            taskSubStep++;
        }
        break;
    case 3:
        effectState.timer++;
        if (effectState.timer > 0x1e) {
            effectState.timer = 0x14;
            if (effectState.messageIndex > 2) {
                effectState.timer = 0;
                effectState.messageIndex = 0;
                taskSubStep++;
            } else {
                effectState.messageIndex++;
                GetSetWork(0x46, 0x1b, (u8)effectState.messageIndex);
            }
        }
        break;
    case 4:
        effectState.timer++;
        if (effectState.timer > 10) {
            effectState.timer = 0;
            // written the other way round from case 3; with the same form the compiler merges the two calls
            if (effectState.messageIndex <= 2) {
                effectState.messageIndex++;
                GetSetWork(0x46, 0x1b, (u8)effectState.messageIndex);
                break;
            }
            effectState.timer = 0;
            effectState.messageIndex = 0;
            taskSubStep++;
        }
        break;
    case 5:
        effectState.timer++;
        if (effectState.timer > 0x1e) {
            effectState.timer = 0;
            effectState.messageIndex = 0;
            taskSubStep++;
        }
        break;
    case 6:
        effectState.timer++;
        if (effectState.timer > 8) {
            effectState.messageIndex++;
            effectState.timer = 0;
            if (effectState.messageIndex > 5) {
                effectState.timer = 0;
                effectState.messageIndex = 0;
                taskSubStep++;
            }
        }
        break;
    case 7:
        effectState.timer++;
        if (effectState.timer > 8) {
            GetSetWork(0x46, 0x1c, 0);
            GetSetWork(0x46, 0x1f, 0);
            GetSetWork(0x46, 0x1d, 0);
            GetSetWork(0x46, 0x1d, 3);
            GetSetWork(0x46, 0x1e, 0);
            effectState.timer = 0;
            effectState.messageIndex = 0;
            taskSubStep++;
        }
        break;
    case 8:
        effectState.messageIndex++;
        if (effectState.messageIndex % 8 == 0) {
            effectState.timer++;
            if (effectState.timer > 5) {
                effectState.timer = 0;
            }
        }
        GetSetWork(0x46, 0x1d, 0);
        if (effectState.messageIndex >= 0x1e) {
            GetSetWork(0x46, 0x1c, 1);
            GetSetWork(0x46, 0x1f, 1);
            GetSetWork(0x46, 0x1d, 1);
            GetSetWork(0x46, 0x1d, 4);
            GetSetWork(0x46, 0x1e, 1);
            effectState.timer = 0;
            effectState.messageIndex = 0;
            taskSubStep++;
        }
        break;
    case 9:
        effectState.timer = 0;
        GetSetWork(0x46, 0x1d, 0);
        GetSetWork(0x46, 0x1d, 1);
        effectState.messageIndex++;
        if (effectState.messageIndex >= 0x1e) {
            GetSetWork(0x46, 0x1c, 2);
            GetSetWork(0x46, 0x1f, 2);
            GetSetWork(0x46, 0x1d, 2);
            GetSetWork(0x46, 0x1d, 5);
            GetSetWork(0x46, 0x1e, 2);
            effectState.timer = 0;
            effectState.messageIndex = 0;
            taskSubStep++;
        }
        break;
    case 10:
        effectState.timer = 0;
        GetSetWork(0x46, 0x1d, 0);
        GetSetWork(0x46, 0x1d, 1);
        GetSetWork(0x46, 0x1d, 2);
        effectState.messageIndex++;
        if (effectState.messageIndex > 0x1e) {
            u32 flag = gameState.slots[localPlayerIndex].flags & 0x8000;
            if (flag == 0) {
                stagesel_loadsel(0x1c5, 0x2000);
            } else if (flag != 0) {
                stagesel_loadsel(0x1c8, 0x2000);
            }
            effectState.timer = 0;
            effectState.messageIndex = 0;
            taskSubStep++;
        }
        break;
    case 11:
        G2x_SetBlendAlpha_((void *)0x04000050, 0x10, 0xe, 0x10 - effectState.messageIndex, 0x10);
        effectState.messageIndex++;
        if (effectState.messageIndex >= 0x10) {
            GetSetWork(0x46, 0x20, 0);
            effectState.timer = 0;
            effectState.messageIndex = 0;
            taskSubStep++;
        }
        break;
    case 12:
        G2x_SetBlendAlpha_((void *)0x04000050, 0x10, 0xe, 0, 0x10);
        effectState.messageIndex++;
        if (effectState.messageIndex >= 0x3c) {
            taskSubStep++;
            effectState.timer = 0;
            effectState.messageIndex = 0;
            ObjMoveInit();
            ObjWorkPoolClear();
            stagesel_dialogDisp(1, 0);
        }
        break;
    case 13:
        effectState.messageIndex++;
        if (effectState.messageIndex >= 0xf0) {
            stagesel_dialogDelete();
            if (effectState.stepIndex != 0) {
                GetSetWork(0x46, 2, 0);
                GetSetWork(0x46, 3, 0);
                GetSetWork(0x46, 4, 0);
            }
            start_select(0);
        }
        break;
    }
    objMoveFunc();
    DrawEntities();
    CommFrameUpdate();
}

// stagesel_syuren, 0x0207a3e4. Runs the training message on the stage select screen: loads its pictures, shows the
// four pages one after the other (each page has its own frame count), then the closing dialog.
void stagesel_syuren(void) {
    u32 times[4] = {38, 10, 30, 10}; // frames of each page
    if (CommFrameSync() == 0) {
        return;
    }
    CommUpdateJoy();
    comWork.send.stageFlag = 1;
    del_please_wait();
    switch (taskSubStep) {
    case 0:
        if (effectState.timer == 0) {
            SoundReq(0x80020000);
            SoundReq(0x22a);
        }
        if (gameState.slots[localPlayerIndex].flags & 0x800) {
            stagesel_loadsel(0x1c5, 0x2000);
        } else {
            stagesel_loadsel(0x1c4, 0x2000);
        }
        effectState.messageIndex++;
        if (effectState.messageIndex > 2) {
            effectState.messageIndex = 0;
            effectState.timer++;
        }
        if (effectState.timer > 6) {
            effectState.timer = 0;
            effectState.messageIndex = 0;
            taskSubStep++;
        }
        break;
    case 1:
        effectState.timer++;
        if (effectState.timer == 0x1e) {
            effectState.timer = 0;
            taskSubStep++;
            GetSetWork(0x46, 0x18, 0);
            sselShakeTimer = 9;
        }
        break;
    case 2:
        effectState.timer++;
        if (effectState.timer == 9) {
            effectState.timer = 0;
            taskSubStep++;
        }
        break;
    case 3:
        effectState.timer++;
        if (effectState.timer == times[effectState.messageIndex]) {
            effectState.timer = 0;
            if (effectState.messageIndex >= 2) {
                GetSetWork(0x46, 0x19, 0);
                GetSetWork(0x46, 0x19, 1);
                GetSetWork(0x46, 0x19, 2);
                GetSetWork(0x46, 0x19, 3);
            }
            if (effectState.messageIndex == 3) {
                effectState.messageIndex++;
                GetSetWork(0x46, 0x18, (u8)effectState.messageIndex);
                GetSetWork(0x46, 0x19, 7);
                sselShakeTimer = 9;
                effectState.timer = 0;
                taskSubStep = 4;
            } else {
                effectState.messageIndex++;
                GetSetWork(0x46, 0x18, (u8)effectState.messageIndex);
                sselShakeTimer = 9;
                taskSubStep = 2;
            }
        }
        break;
    case 4:
        effectState.timer++;
        if (effectState.timer == 10) {
            if (gameState.slots[localPlayerIndex].flags & 0x800) {
                stagesel_loadsel(0x1c8, 0x2000);
            } else {
                stagesel_loadsel(0x1c7, 0x2000);
            }
        }
        if (effectState.timer == 0x78) {
            effectState.timer = 0;
            taskSubStep = 5;
            if (gameState.slots[localPlayerIndex].counter >= 5) {
                stagesel_dialogDisp(2, 0);
            } else {
                stagesel_dialogDisp(8, 0);
            }
        }
        break;
    case 5:
        effectState.timer++;
        if (effectState.timer == 0xf0) {
            stagesel_dialogDelete();
            effectState.timer = 0;
            if (effectState.stepIndex != 0) {
                GetSetWork(0x46, 2, 0);
                GetSetWork(0x46, 3, 0);
                GetSetWork(0x46, 4, 0);
            }
            start_select(0);
        }
        break;
    }
    mapState.scrollX = 8;
    stagesel_scroll();
    objMoveFunc();
    DrawEntities();
    CommFrameUpdate();
}

// stagesel_message, 0x0207a790. Stage select message sequence: taskSubStep 0 opens the message, 1 waits for the
// message frames to finish and then starts the selection. Runs once per frame.
void stagesel_message(void) {
    u32 times[11] = {240, 240, 240, 240, 240, 240, 600, 600, 240, 240, 240}; // frames of each message
    if (CommFrameSync() == 0) {
        return;
    }
    CommUpdateJoy();
    comWork.send.stageFlag = 1;
    del_please_wait();
    switch (taskSubStep) {
    case 0:
        stagesel_dialogDisp((u8)effectState.messageIndex, 0);
        taskSubStep++;
        break;
    case 1:
        effectState.timer = effectState.timer + 1;
        if (effectState.timer == times[effectState.messageIndex]) {
            stagesel_dialogDelete();
            ObjMoveInit();
            ObjWorkPoolClear();
            if (effectState.stepIndex != 0) {
                GetSetWork(0x46, 2, 0);
                GetSetWork(0x46, 3, 0);
                GetSetWork(0x46, 4, 0);
            }
            if (effectState.messageIndex == 0) {
                start_select(0);
            } else {
                start_select(1);
            }
        }
        break;
    }
    objMoveFunc();
    DrawEntities();
    CommFrameUpdate();
}

// Saves, fades to white, turns wireless off and goes back to the title; a failed save shows a message first.
void ssel_pause_return_to_title(void) {
    u8 one;
    switch (taskSubStep) {
    case 0: {
        int result = stagesel_save(localPlayerIndex);
        if (result == 0) {
            taskSubStep++;
            return;
        }
        if ((u32)(result - 3) <= 1) {
            Task_Chain(0xb);
            return;
        }
        stagesel_dialogDisp(0xb, 0);
        taskSubStep = 0x64;
        effectState.timer = 0x78;
        break;
    }
    case 1: {
        u8 zero = 0;
        u8 eight = 8;
        effectState.timer = zero;
        blendRequest.resetValue = -1;
        FadeSet(3, eight);
        eff_white_out_init(eight + 0x880);
        sselWhiteOutCounter = zero;
        taskSubStep++;
        break;
    }
    case 2:
        if (CommFrameSync() != 0 && effectState.timer < 0x3c) {
            if (sselWhiteOutCounter == 8) {
                displayState.blendAlpha = 0;
                displayState.blendCnt = 0;
            }
            sselWhiteOutCounter++;
            if (blendRequest.blendEnabled != 0) {
                return;
            }
            CommUpdateJoy();
            CommFrameUpdate();
            effectState.timer++;
        } else {
            taskSubStep++;
        }
        break;
    case 3: {
        void *manager;
        s32 state;
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
            manager = Knife_Comm_WirelessManager_getInstance();
            state = ((Knife::Comm::WirelessManager *)manager)->getState();
            if (Knife_Comm_WirelessManager_isCallPending(manager)) {
                return;
            }
            one = 1;
            sselClosing = one;
            switch (state) {
            case 0:
                break;
            case 3:
            case 0xd:
            case 0xf:
                return;
            case 8:
                Knife_Comm_WirelessManager_turnOff(manager);
                commClosing = one;
                return;
            case 0xb:
                commClosing = one;
                return;
            default:
                Knife_Comm_WirelessManager_turnOff(manager);
                commClosing = 1;
                return;
            }
        }
        DispReset();
        *(u16 *)0x05000000 = 0x6739;
        mainPaletteBuffer[0] = 0x6739;
        MessageInitialize();
        TelopInitialize();
        ComInitState();
        *(volatile u8 *)&commClosing = 0;
        if (*(volatile u8 *)&sselClosing == 0) {
            Task_Chain(7);
            subTask_game_start_reload();
            ChangeSubTask(3);
            taskSubStep = 1;
        } else {
            Task_Chain(0xc);
        }
        break;
    }
    case 0x64:
        effectState.timer--;
        if (effectState.timer != 0) {
            return;
        }
        stagesel_dialogDelete();
        taskSubStep = 1;
        break;
    }
}

// stagesel_dialog, 0x0207abb4. Stage select dialog, once per frame. taskSubStep 0 waits for the answer of the
// selection dialog (&sselPauseDialog), 1 waits for the confirmation in the pause dialog.
void stagesel_dialog(void) {
    u16 value;
    if (CommFrameSync() == 0) {
        return;
    }
    CommUpdateJoy();
    value = playerKeys[0];
    playerKeys[1] = value;
    playerKeys[2] = value;
    playerKeys[3] = value;
    Knife_Message_selectionDialog_update(&sselPauseDialog);
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0 || localPlayerIndex == 0) {
        ssel_pause_dialogUpdate();
    }
    stagesel_scroll();
    objMoveFunc();
    DrawEntities();
    CommFrameUpdate();
    switch (taskSubStep) {
    case 0:
        if (Knife_Message_selectionDialog_getResult(&sselPauseDialog) == 2) {
            taskStep = 4;
            return;
        }
        if (Knife_Message_selectionDialog_getResult(&sselPauseDialog) != 1) {
            return;
        }
        if (sselPauseDialog.selected == 0) {
            taskStep = 4;
            return;
        }
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
            ssel_pause_dialogDisp(0x900, 4, 0);
        } else {
            ssel_pause_dialogDisp(0x8ff, 6, 0);
        }
        taskSubStep = 1;
        return;
    case 1:
        if (Knife_Message_selectionDialog_getResult(&sselPauseDialog) == 2) {
            ssel_pause_dialogDisp(0x901, 6, 0);
            taskSubStep = 0;
            return;
        }
        if (Knife_Message_selectionDialog_getResult(&sselPauseDialog) != 1) {
            return;
        }
        if (sselPauseDialog.selected == 0) {
            ssel_pause_dialogDisp(0x901, 6, 0);
            taskSubStep = 0;
            return;
        }
        taskStep = 0xa;
        taskSubStep = 0;
        SoundReq(0x80040000);
        return;
    }
}

// stagesel_scroll, 0x0207ad60. Moves the stage select camera towards the followed entity (one pixel per frame, limited
// to 8 pixels around its fixed offset), copies the scroll positions to the BG layers and plays the scroll shake.
void stagesel_scroll(void) {
    Entity *focus;
    s32 goal;
    s32 current;

    focus = mapState.target;
    if (focus == NULL) {
        return;
    }
    goal = (s16)(focus->x.HALF.HI - 0x78);
    if (goal < -8) {
        goal = -8;
    }
    if (goal > 8) {
        goal = 8;
    }
    current = mapState.scrollX;
    if (current != goal && current - 1 != goal && current + 1 != goal) {
        mapState.scrollX = (current < goal) ? current + 1 : current - 1;
    }
    if (mapState.scrollX == 6) {
        if (effectState.scrollWork != 0) {
            mapState.scrollX = 7;
        }
    }
    displayState.bg[3].scrollX = mapState.scrollX;
    displayState.bg[2].scrollX = displayState.bg[3].scrollX;
    displayState.bg[1].scrollX = displayState.bg[2].scrollX;
    displayState.bg[1].scrollX = displayState.bg[3].scrollX - (u16)effectState.tenkuScroll;
    goal = (s16)(focus->y.HALF.HI - 0x48);
    if (goal < -8) {
        goal = -8;
    }
    if (goal > -8) {
        goal = -8;
    }
    current = mapState.scrollY;
    if (current != goal) {
        if (current < goal) {
            current = current + 1;
        } else {
            current = current - 1;
        }
        mapState.scrollY = current;
    }
    displayState.bg[3].scrollY = mapState.scrollY;
    displayState.bg[2].scrollY = displayState.bg[3].scrollY;
    displayState.bg[1].scrollY = displayState.bg[2].scrollY;
    u16 shake[10] = {2, 0xfffe, 2, 0xfffe}; // vertical offsets, indexed by the frames left
    if (sselShakeTimer != 0) {
        displayState.bg[3].scrollY += shake[sselShakeTimer];
        sselShakeTimer--;
        displayState.bg[2].scrollY = displayState.bg[3].scrollY;
        displayState.bg[1].scrollY = displayState.bg[2].scrollY;
    }
}

// stagesel_save (0x0207aeec): stores the flags and the slot word of one player in the save entry of the selected file
// and writes the file.
int stagesel_save(u8 player) {
    MultiSioEntry *entry = &saveSlots[multiSioSelect.index];
    GameSlot *src = &gameState.slots[player];

    entry->word00 = src->flags;
    entry->b05 = src->fieldBits;
    entry->h06 = src->counter;
    MIi_CpuCopy32(&gameState.slotWords[player], &entry->b48, 4);
    return Save4SwordsFile(multiSioSelect.index);
}
