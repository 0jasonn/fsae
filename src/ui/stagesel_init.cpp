#include "engine/functions.h"
#include "sdk/mi/mi_uncompress.h"
#include "ui/stagesel.h"
#include "global.h"
#include "engine/disp_reset.h"
#include "engine/local_player_index.h"
#include "ui/stagesel_common.h"
#include "knife/comm/commframe_sync.h"
#include "engine/task_state.h"
#include "engine/obj_move_func.h"
#include "engine/map_state.h"
#include "engine/display_state.h"
#include "engine/blend_request.h"
#include "engine/irq.h"
#include "engine/misc.h"
#include "knife/comm/singleplay_init.h"
#include "actor/object/zeldafade.h"
#include "engine/player.h"
#include "game/scene.h"
#include "types.h"
#include "engine/palette_buff.h"
#include "knife/app/knife_app.h"

// Stage select set-up: loading the screen and character graphics, starting the selection, the please wait sprites and
// the demo step.

// Request block of the stage select resource loader: resource id, VRAM destination and an unused word.
typedef struct SselLoadRequest {
    u32 resourceId;
    u32 dstAddr;
    u32 unused;
} SselLoadRequest;

// stagesel_loadsel (0x02078638): decompresses an LZ16 resource of the Zelda archive into the BG VRAM at 0x06000000 + mode.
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
        sselObjTable.charScrDelay = loadIndex - 0x15;
        ssel_char_scr(KnifeApp_getInstance()->stageCursor);
        SetCgColor(0, 0x6739);
        ObjWorkPoolClear();
        ObjMoveInit();
        MessageInitialize();
        taskSubStep++;
        sselObjTable.pleaseWait = 0;
        sselObjTable.shakeTimer = 0;
        effectState.timer = 0xa;
        effectState.messageIndex = 0;
        sselObjTable.tutorialActive = 0;
        sselObjTable.tutorialTimer = 0;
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
    sselObjTable.unk_0c = 0;
    sselObjTable.unk_1c = 0;
    sselObjTable.cursor = 0;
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
    sselObjTable.unk_00 = 0;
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
    if ((sselObjTable.loadFlags & 1) == 0) {
        sselDialogParams.charDma[0].src = (void *)((u32)data_02148fa0 + 0x2000);
        sselDialogParams.charDma[1].src = (void *)((u32)data_02140fa0 + 0x4000);
        sselDialogParams.charDma[3].src = (void *)((u32)data_02148fa0 + 0x4000);
        sselDialogParams.charDma[5].src = (void *)((u32)data_02150fa0 + 0x4000);
        sselObjTable.loadFlags |= 1;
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
            sselObjTable.charScrDelay = 0;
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
    sselObjTable.cursor = cursor;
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

    if (sselObjTable.pleaseWait != 0) {
        return;
    }
    work = GetSetWork(0x46, 5, 0);
    sselObjTable.pleaseWait = work;
    work->x.HALF.HI = 0x78;
    sselObjTable.pleaseWait->y.HALF.HI = 0x50;
    sselObjTable.pleaseWait->spriteIndex = 0x4e;
    sselObjTable.pleaseWait->spriteSettings.palette = 0;
}

// Removes the please wait message object, if one is shown
void del_please_wait(void) {
    if (sselObjTable.pleaseWait == 0) {
        return;
    }
    PutObjWork(sselObjTable.pleaseWait);
    sselObjTable.pleaseWait = 0;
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
            sselObjTable.unk_0c = GetSetWork(0x46, 2, 0);
            sselObjTable.unk_1c = GetSetWork(0x46, 3, 0);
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
