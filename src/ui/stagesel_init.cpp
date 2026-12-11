#include "engine/functions.h"
#include "sdk/mi/mi_uncompress.h"
#include "ui/stagesel.h"
#include "global.h"
#include "engine/disp_reset.h"
#include "engine/local_player_index.h"
#include "ui/stagesel_common.h"
#include "knife/comm/commframe_sync.h"
#include "engine/data_0212c500.h"
#include "engine/data_0212c564.h"
#include "engine/map_state.h"
#include "engine/display_state.h"
#include "engine/blend_request.h"
#include "engine/irq.h"
#include "engine/misc.h"
#include "knife/comm/singleplay_init.h"
#include "actor/object/zeldafade.h"
#include "game/player_flags.h"
#include "game/scene.h"
#include "types.h"
#include "engine/palette_buff.h"

// Stage select set-up: stagesel_loadsel, stagesel_init0, stagesel_init, ssel_char_scr, effect_char_load,
// start_select, set_please_wait, del_please_wait, stagesel_demo.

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

// stagesel_init0, 0x0207868c. Stage select setup, run once per frame by the state in data_0212c4dc:
// 0 loads the graphics, 1 waits for the wireless check, 2 waits for the partner and sets their player flags.
void stagesel_init0(void) {
    switch (data_0212c4dc) {
    case 0: {
        u16 loadIndex = 0x14;
        DispReset();
        CgLoad(0xf);
        DataLoad(loadIndex);
        data_02171d58.unk_10 = loadIndex - 0x15;
        ssel_char_scr(((u8 *)KnifeApp_getInstance())[0xcb0]);
        SetCgColor(0, 0x6739);
        ObjWorkPoolClear();
        ObjMoveInit();
        MessageInitialize();
        data_0212c4dc++;
        data_02171d58.pleaseWait = 0;
        data_02171d58.unk_18 = 0;
        effectState.timer = 0xa;
        effectState.messageIndex = 0;
        data_02171d58.tutorialActive = 0;
        data_02171d58.tutorialTimer = 0;
        ComRequest(4);
        if (data_0212c4d0 == 5) {
            return;
        }
        func_020827a8(5);
        return;
    }
    case 1: {
        if (WXC_GetStateCode() != 1) {
            return;
        }
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
            u8 next = data_0212c4dc + 1;
            effectState.timer = 0;
            data_0212c4dc = next;
            ComRequest(5);
        } else {
            data_0212c4dc = 0;
            data_0212c500++;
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
        if ((enemyTypeFlags[localPlayerIndex].flags & 0x1000) != 0) {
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
        partnerCount = data_0212c500;
        effectState.timer = 0;
        data_0212c500 = partnerCount + 1;
        data_0212c4dc = 0;
        return;
    }
    }
}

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
    data_02171d58.unk_0c = 0;
    data_02171d58.unk_1c = 0;
    data_02171d58.unk_08 = 0;
    displayState.blendCnt = 0x3fbf;
    displayState.blendAlpha = 0x70c;
    ZeldaFadeSet(0, 1);
    GetSetWork(0x46, 0, 0);
    GetSetWork(0x46, 1, 0);
    data_0212c564();
    func_020830ec();
    data_0212c500++;
    effectState.timer = 0x6a;
    effectState.scrollWork = 8;
    frameState.unk_05 = 1;
    data_02171d58.unk_00 = 0;
    effectState.stepIndex = ClearKeyCheck();
    effectState.fadeActive = effectState.stepIndex != 0 ? 6 : 5;
    gameState.difficulty = 0;
    data_0212c4f8 = 0;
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

void ssel_char_scr(u8 index) {
    u32 flags;
    switch (index) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 6:
    generic:
        flags = enemyTypeFlags[localPlayerIndex].flags;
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
            u32 f4 = enemyTypeFlags[localPlayerIndex].flags;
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
            flags = enemyTypeFlags[localPlayerIndex].flags;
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
        flags = enemyTypeFlags[localPlayerIndex].flags;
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
    if ((data_02171d58.loadFlags & 1) == 0) {
        *(u32 *)(data_02116720 + 0xa4) = (u32)data_02148fa0 + 0x2000;
        *(u32 *)(data_02116720 + 0xac) = (u32)data_02140fa0 + 0x4000;
        *(u32 *)(data_02116720 + 0xbc) = (u32)data_02148fa0 + 0x4000;
        *(u32 *)(data_02116720 + 0xcc) = (u32)data_02150fa0 + 0x4000;
        data_02171d58.loadFlags |= 1;
    }
    func_020845b0(0x6404000, (void *)data_021167c4[index * 2], (u16)data_021167c4[index * 2 + 1]);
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
        if ((enemyTypeFlags[localPlayerIndex].flags & 0x800) != 0) {
            data_02171d58.unk_10 = 0;
            GetSetWork(0x46, 0x16, index);
            GetSetWork(0x46, 0x21, 0);
        }
        if (mode == 0) {
            SoundReq(0x1ea);
        }
        return;
    case 5:
        ssel_char_scr(index);
        if ((enemyTypeFlags[localPlayerIndex].flags & 0x8000) != 0) {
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

    effect_char_load(*((u8 *)KnifeApp_getInstance() + 0xcb0), mode);
    GetSetWork(0x46, 6, *((u8 *)KnifeApp_getInstance() + 0xcb0));
    cursor = GetSetWork(0x46, 7, 0);
    mapState.target = cursor;
    data_02171d58.unk_08 = cursor;
    data_0212c4dc = 0;
    data_0212c500 = 4;
    if (localPlayerIndex != 0) {
        set_please_wait();
    } else {
        del_please_wait();
    }
}

// Shows the please wait message object (once) with the three waiting text sprites
void set_please_wait(void) {
    Entity *work;

    if (data_02171d58.pleaseWait != 0) {
        return;
    }
    work = GetSetWork(0x46, 5, 0);
    data_02171d58.pleaseWait = work;
    work->x.HALF.HI = 0x78;
    data_02171d58.pleaseWait->y.HALF.HI = 0x50;
    data_02171d58.pleaseWait->unk_1b = 0x4e;
    data_02171d58.pleaseWait->spriteSettings.b16 = 0;
}

// Removes the please wait message object, if one is shown
void del_please_wait(void) {
    if (data_02171d58.pleaseWait == 0) {
        return;
    }
    PutObjWork(data_02171d58.pleaseWait);
    data_02171d58.pleaseWait = 0;
}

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
            data_02171d58.unk_0c = GetSetWork(0x46, 2, 0);
            data_02171d58.unk_1c = GetSetWork(0x46, 3, 0);
            mapState.target = GetSetWork(0x46, 4, 0);
            effectState.timer = 0x1e;
            data_0212c500 = 3;
        } else {
            ComRequest(5);
            start_select(0);
        }
    }
    data_0212c564();
    func_020830ec();
}
