// The termination notice screen: its task step, setup and per-frame move.

#include "engine/functions.h"
#include "engine/bg_cnt_table.h"
#include "sdk/gx/gx.h"
#include "engine/task_state.h"
#include "engine/palette_buff.h"
#include "engine/effect_state.h"
#include "engine/display_state.h"
#include "engine/disp_reset.h"
#include "knife/app/knife_hud.h"
#include "global.h"
#include "knife/subtask/game_start.h"
#include "knife/app/knife_app.h"
#include "knife/comm/msgscrn.h"
#include "engine/obj_move_func.h"
#include "engine/blend_request.h"
#include "types.h"
#include "engine/vblank_request.h"
#include "game/keyread.h"

// Steps of the terminate information screen (taskStep)
static VoidFunc terminateInfoFuncs[] = {terminateInfo_init, terminateInfo_move};

// Message screen of the terminate information
static KnifeMsgScrn terminateMsgScreen = {
    (u16 *)0x06001000, (u8 *)0x06008000, {0}, 0, 0x3000, 0x17, 0x11, 0, 1, 1, 15, {1}, 240,
};

// TerminateInfoInfoTask() (0x020c8998): calls the terminate handler for the state byte at taskStep
void TerminateInfoInfoTask(void) {
    terminateInfoFuncs[taskStep]();
}

// terminateInfo_init() (0x020c89bc): sets up the screen of the terminate information: VRAM, objects, the palette
// and the BG controls, the message screen, the HUD state and the fade, then advances the step byte
void terminateInfo_init(void) {
    KnifeApp *app;
    u32 *dispcnt;
    u32 base;
    Knife_Comm_WirelessManager_getInstance();
    DispReset();
    ObjWorkPoolClear();
    ObjMoveInit();
    VGroupInit();
    InitObjColor();
    MessageInitialize();
    TelopInitialize();
    base = 0x06014000;
    MIi_CpuClearFast(0, (void *)base, 0x4000);
    MIi_CpuClearFast(0, (void *)(base - 0x13000), 0x800);
    CgLoad(0x15);
    DataLoad(0x1b);
    SetCgColor(0, 0);
    *(u16 *)0x05000000 = 0;
    mainPaletteBuffer[0] = 0;
    dispcnt = (u32 *)0x04001000;
    *dispcnt = *dispcnt & ~0x1f00;
    ChangeSubTask(8);
    DispBg_set(&displayState.bg[0], bgCntTable[0x12]);
    displayState.displayFlags = 0x1340;
    DispBg_set(&displayState.bg[1], bgCntTable[0x15]);
    CockpitRequestRedraw();
    GX_DispOn();
    *dispcnt = *dispcnt | 0x10000;
    app = KnifeApp_getInstance();
    terminateMsgScreen.appWork = &app->screenTokenizer;
    MIi_CpuClear16(5, terminateMsgScreen.screenBuffer, 0x600);
    knife_MakeMsgScreen(0x7f4, &terminateMsgScreen);
    app = KnifeApp_getInstance();
    app->hud.setStateOne();
    effectState.timer = 0xb4;
    FadeSet(0, 8);
    taskStep++;
    taskSubStep = 0;
}

// Shows the screen for 0xb4 frames, then waits for the A button, fades to white and goes back to the title.
void terminateInfo_move(void) {
    KnifeApp *app;
    EffectState *block;
    u16 timer;

    app = KnifeApp_getInstance();
    switch (taskSubStep) {
    case 0:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        block = &effectState;
        timer = block->timer;
        if (timer != 0) {
            timer = timer - 1;
            block->timer = timer;
            if (block->timer == 0) {
                app->hud.setStateThree();
            }
        } else {
            app->hud.update(drawBufferIndex);
            if ((keysPressed & 1) != 0) {
                SoundReq(0x3e);
                FadeSet(3, 8);
                eff_white_out_init(0x888);
                taskSubStep++;
                block->timer = 4;
            }
        }
        break;
    case 1:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        timer = effectState.timer;
        if (timer != 0) {
            timer = timer - 1;
            effectState.timer = timer;
            if (effectState.timer == 0) {
                Task_Chain(7);
                subTask_game_start_reload();
                ChangeSubTask(3);
                taskSubStep = 1;
            }
        }
        break;
    }
    objMoveFunc();
    DrawEntities();
}
