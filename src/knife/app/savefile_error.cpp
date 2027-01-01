// The boot error screen of a damaged save file (0x020c83b8-0x020c8998): its task step, the blinking A button, the
// setup and the per-frame move.

#include "engine/functions.h"
#include "global.h"
#include "knife/subtask/game_start.h"
#include "engine/vblank_request.h"
#include "engine/bg_cnt_table.h"
#include "sdk/gx/gx.h"
#include "game/backup.h"
#include "engine/palette_buff.h"
#include "engine/display_state.h"
#include "engine/disp_reset.h"
#include "engine/backup_media.h"
#include "engine/blend_request.h"
#include "engine/obj_move_func.h"
#include "engine/effect_state.h"
#include "game/keyread.h"
#include "sdk/mi/mi_memory.h"
#include "knife/app/knife_app.h"
#include "knife/comm/msgscrn.h"

// y offsets of the blinking part of the A button
static const s32 aButtonBlinkOffsetsY[2] = {19, 21};

// Steps of the boot error screen (taskStep)
static VoidFunc bootErrorInfoFuncs[] = {savefile_error_init, savefile_error_move};

// Message screen of the save file error
static KnifeMsgScrn saveErrorMsgScreen = {
    (u16 *)0x06001000, (u8 *)0x06008000, {0}, 0, 0x3000, 0x07, 0x11, 0, 1, 1, 15, {1}, 240,
};

// BootErrorInfoTask() (0x020c83b8): calls the boot error handler for the state byte at taskStep
void BootErrorInfoTask(void) {
    bootErrorInfoFuncs[taskStep]();
}

// One OAM slot of the buffer: attributes 0 and 1 as one word, then attribute 2.
typedef struct OamE {
    u32 a01;
    u16 a2;
    u16 pad;
} OamE;

static inline void SetOam(OamE *o, s32 x, s32 y, u32 flags, u16 a2) {
    o->a01 = (y & 0xff) | flags | ((u32)(x & 0x1ff) << 16);
    o->a2 = a2;
}

// disp_A_button(long, long) (0x020c83dc): writes the three OAM entries of the "A" button sprite (slots 16 to 18 of
// the OAM buffer selected by drawBufferIndex) and advances the 30-step blink counter
void disp_A_button(s32 x, s32 y) {
    u32 counter;
    OamE *oam;

    oam = (OamE *)(objAffineSet + drawBufferIndex * 0x400 + 0x80);
    counter = aButtonBlinkCount;
    SetOam(&oam[0], x, y, 0x40000000, 0x5600);
    SetOam(&oam[1], x - 1, y + aButtonBlinkOffsetsY[counter / 15], 0x4000 | 0x80000000, 0x5604);
    SetOam(&oam[2], x - 1, y + 0x1f, 0x40004000, 0x560c);
    aButtonBlinkCount = (counter + 1) % 30;
}

// savefile_error_init() (0x020c84ac): sets up the screen of the save file error: VRAM, the object and sound
// setup, the message screen for the state in taskSubStep and the fade, then advances the step byte
void savefile_error_init(void) {
    u8 *app;
    u8 *cell;
    u16 *pal;
    s32 state;

    Knife_Comm_WirelessManager_getInstance();
    aButtonBlinkCount = 0;
    DispReset();
    ObjWorkPoolClear();
    ObjMoveInit();
    VGroupInit();
    InitObjColor();
    MessageInitialize();
    TelopInitialize();
    MIi_CpuClearFast(0, (void *)0x06014000, 0x4000);
    MIi_CpuClearFast(0, (void *)0x06001000, 0x800);
    CgLoad(0x15);
    DataLoad(0x1b);
    app = (u8 *)KnifeApp_getInstance();
    cell = KnifeApp_getZeldaResource_08ddcc(app, 0x36);
    CgPalletSet((u16 *)cell, 0x10, 1);
    SetCgColor(0, 0);
    pal = (u16 *)0x05000000;
    *pal = 0;
    mainPaletteBuffer[0] = 0;
    subTask_init_vram(1);
    *(u32 *)0x04001000 = *(u32 *)0x04001000 & ~0x1f00;
    pal[0x200] = 0;
    mainPaletteBuffer[0] = 0;
    eff_fade_in_init(0x888);
    DispBg_set(&displayState.bg[0], bgCntTable[0x12]);
    displayState.displayFlags = 0x1340;
    DispBg_set(&displayState.bg[1], bgCntTable[0x15]);
    displayState.displayFlags |= 0x1b40;
    CockpitRequestRedraw();
    GX_DispOn();
    *(u32 *)0x04001000 |= 0x10000;
    saveErrorMsgScreen.appWork = &KnifeApp_getInstance()->screenTokenizer;
    state = (s32)Knife_getSaveLoadState();
    switch (state) {
    case 0:
        MIi_CpuClear16(5, saveErrorMsgScreen.screenBuffer, 0x600);
        taskSubStep = 0x14;
        effectState.timer = 8;
        break;
    case 3:
        MIi_CpuClear16(5, saveErrorMsgScreen.screenBuffer, 0x600);
        knife_MakeMsgScreen(0x7f3, &saveErrorMsgScreen);
        effectState.timer = 0xb4;
        taskSubStep = 0xa;
        break;
    case 4:
        MIi_CpuClear16(5, saveErrorMsgScreen.screenBuffer, 0x600);
        knife_MakeMsgScreen(0x7f1, &saveErrorMsgScreen);
        *(u32 *)0x04001000 = *(u32 *)0x04001000 & ~0x10000;
        ChangeSubTask(0);
        requestedSubTaskId = 0;
        taskSubStep = 0xff;
        break;
    case 1:
        MIi_CpuClear16(5, saveErrorMsgScreen.screenBuffer, 0x600);
        knife_MakeMsgScreen(0x7f3, &saveErrorMsgScreen);
        effectState.timer = 0xb4;
        taskSubStep = 0;
        break;
    default:
        break;
    }
    FadeSet(0, 8);
    taskStep++;
}

// savefile_error_move() (0x020c8724): per-frame handler of the save data error screen; the state byte is
// taskSubStep.
void savefile_error_move(void) {
    CgPalletSet((u16 *)KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x5f), 0x15, 1);
    switch (taskSubStep) {
    case 0:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        if (effectState.timer == 0) {
            disp_A_button(0xe0, 0x94);
            if ((keysPressed & 1) != 0) {
                SoundReq(0x3e);
                disp_A_button(0x140, 0x94);
                MIi_CpuClear16(5, saveErrorMsgScreen.screenBuffer, 0x600);
                knife_MakeMsgScreen(0x7f7, &saveErrorMsgScreen);
                effectState.timer = 0x78;
                taskSubStep++;
            }
        } else {
            effectState.timer--;
        }
        break;
    case 1:
        disp_A_button(0x140, 0x94);
        if (effectState.timer == 0x3c) {
            Knife_InitialSaveFileALL();
        }
        effectState.timer--;
        if (effectState.timer == 0) {
            FadeSet(1, 8);
            eff_fade_out_init(0x888);
            taskSubStep++;
        }
        break;
    case 2:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        Task_Chain(0);
        ChangeSubTask(2);
        break;
    case 10:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        if (effectState.timer == 0) {
            disp_A_button(0xe0, 0x94);
            if ((keysPressed & 1) != 0) {
                SoundReq(0x3e);
                disp_A_button(0x140, 0x94);
                MIi_CpuClear16(5, saveErrorMsgScreen.screenBuffer, 0x600);
                knife_MakeMsgScreen(0x7f7, &saveErrorMsgScreen);
                effectState.timer = 0x78;
                taskSubStep++;
            }
        } else {
            effectState.timer--;
        }
        break;
    case 11:
        disp_A_button(0x140, 0x94);
        if (effectState.timer == 0x3c) {
            func_021870e0(0);
            Knife_InitialSaveFileALL();
        }
        effectState.timer--;
        if (effectState.timer == 0) {
            FadeSet(1, 8);
            eff_fade_out_init(0x888);
            taskSubStep++;
        }
        break;
    case 12:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        Task_Chain(0);
        ChangeSubTask(2);
        break;
    case 20:
        Task_Chain(0);
        ChangeSubTask(2);
        break;
    case 255:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        break;
    }
    objMoveFunc();
    DrawEntities();
}
