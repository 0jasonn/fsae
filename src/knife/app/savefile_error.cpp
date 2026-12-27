#include "engine/functions.h"
#include "engine/bg_cnt_table.h"
#include "sdk/gx/gx.h"
#include "game/backup.h"
#include "engine/palette_buff.h"
#include "engine/display_state.h"
#include "engine/disp_reset.h"
#include "global.h"
#include "engine/backup_media.h"
#include "engine/blend_request.h"
#include "engine/obj_move_func.h"
#include "engine/effect_state.h"
#include "game/keyread.h"
#include "knife/subtask/game_start.h"
#include "sdk/mi/mi_memory.h"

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
    app = (u8 *)KnifeApp_getInstance();
    *(u8 **)((u8 *)bootErrorInfoFuncs + 0x3c) = app + 0x1bc;
    state = (s32)Knife_getSaveLoadState();
    switch (state) {
    case 0:
        MIi_CpuClear16(5, (void *)bootErrorInfoFuncs[2], 0x600);
        taskSubStep = 0x14;
        effectState.timer = 8;
        break;
    case 3:
        MIi_CpuClear16(5, (void *)bootErrorInfoFuncs[2], 0x600);
        knife_MakeMsgScreen(0x7f3, saveErrorMsgScreen);
        effectState.timer = 0xb4;
        taskSubStep = 0xa;
        break;
    case 4:
        MIi_CpuClear16(5, (void *)bootErrorInfoFuncs[2], 0x600);
        knife_MakeMsgScreen(0x7f1, saveErrorMsgScreen);
        *(u32 *)0x04001000 = *(u32 *)0x04001000 & ~0x10000;
        ChangeSubTask(0);
        requestedSubTaskId = 0;
        taskSubStep = 0xff;
        break;
    case 1:
        MIi_CpuClear16(5, (void *)bootErrorInfoFuncs[2], 0x600);
        knife_MakeMsgScreen(0x7f3, saveErrorMsgScreen);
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
                MIi_CpuClear16(5, (void *)bootErrorInfoFuncs[2], 0x600);
                knife_MakeMsgScreen(0x7f7, saveErrorMsgScreen);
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
                MIi_CpuClear16(5, (void *)bootErrorInfoFuncs[2], 0x600);
                knife_MakeMsgScreen(0x7f7, saveErrorMsgScreen);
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
