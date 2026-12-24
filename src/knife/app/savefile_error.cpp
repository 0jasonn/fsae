#include "engine/functions.h"
#include "sdk/gx/gx.h"
#include "game/backup.h"
#include "engine/palette_buff.h"
#include "engine/display_state.h"
#include "engine/disp_reset.h"
#include "global.h"
#include "engine/backup_media.h"
#include "engine/blend_request.h"
#include "engine/data_0212c564.h"
#include "engine/effect_state.h"
#include "game/keyread.h"
#include "knife/subtask/game_start.h"
#include "sdk/mi/mi_memory.h"

// savefile_error_init() (0x020c84ac): sets up the screen of the save file error: VRAM, the object and sound
// setup, the message screen for the state in data_0212c4dc and the fade, then advances the step byte
void savefile_error_init(void) {
    u8 *app;
    u8 *cell;
    u16 *pal;
    s32 state;

    func_020909c8();
    data_021870b0 = 0;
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
    data_021355a0[0] = 0;
    subTask_init_vram(1);
    *(u32 *)0x04001000 = *(u32 *)0x04001000 & ~0x1f00;
    pal[0x200] = 0;
    data_021355a0[0] = 0;
    eff_fade_in_init(0x888);
    DispBg_set(&displayState.bg[0], ((const u16 *)data_020ce4d0)[0x12]);
    displayState.displayFlags = 0x1340;
    DispBg_set(&displayState.bg[1], ((const u16 *)data_020ce4d0)[0x15]);
    displayState.displayFlags |= 0x1b40;
    func_02026774();
    GX_DispOn();
    *(u32 *)0x04001000 |= 0x10000;
    app = (u8 *)KnifeApp_getInstance();
    *(u8 **)((u8 *)data_021271cc + 0x3c) = app + 0x1bc;
    state = (s32)Knife_getSaveBuffer();
    switch (state) {
    case 0:
        MIi_CpuClear16(5, (void *)data_021271cc[2], 0x600);
        data_0212c4dc = 0x14;
        effectState.timer = 8;
        break;
    case 3:
        MIi_CpuClear16(5, (void *)data_021271cc[2], 0x600);
        knife_MakeMsgScreen(0x7f3, data_021271d4);
        effectState.timer = 0xb4;
        data_0212c4dc = 0xa;
        break;
    case 4:
        MIi_CpuClear16(5, (void *)data_021271cc[2], 0x600);
        knife_MakeMsgScreen(0x7f1, data_021271d4);
        *(u32 *)0x04001000 = *(u32 *)0x04001000 & ~0x10000;
        func_020827a8(0);
        data_0212c508 = 0;
        data_0212c4dc = 0xff;
        break;
    case 1:
        MIi_CpuClear16(5, (void *)data_021271cc[2], 0x600);
        knife_MakeMsgScreen(0x7f3, data_021271d4);
        effectState.timer = 0xb4;
        data_0212c4dc = 0;
        break;
    default:
        break;
    }
    FadeSet(0, 8);
    data_0212c500++;
}

// savefile_error_move() (0x020c8724): per-frame handler of the save data error screen; the state byte is
// data_0212c4dc.
void savefile_error_move(void) {
    CgPalletSet((u16 *)KnifeApp_getZeldaResource_08ddcc(KnifeApp_getInstance(), 0x5f), 0x15, 1);
    switch (data_0212c4dc) {
    case 0:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        if (effectState.timer == 0) {
            disp_A_button(0xe0, 0x94);
            if ((data_0212c510 & 1) != 0) {
                SoundReq(0x3e);
                disp_A_button(0x140, 0x94);
                MIi_CpuClear16(5, (void *)data_021271cc[2], 0x600);
                knife_MakeMsgScreen(0x7f7, data_021271d4);
                effectState.timer = 0x78;
                data_0212c4dc++;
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
            data_0212c4dc++;
        }
        break;
    case 2:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        Task_Chain(0);
        func_020827a8(2);
        break;
    case 10:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        if (effectState.timer == 0) {
            disp_A_button(0xe0, 0x94);
            if ((data_0212c510 & 1) != 0) {
                SoundReq(0x3e);
                disp_A_button(0x140, 0x94);
                MIi_CpuClear16(5, (void *)data_021271cc[2], 0x600);
                knife_MakeMsgScreen(0x7f7, data_021271d4);
                effectState.timer = 0x78;
                data_0212c4dc++;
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
            data_0212c4dc++;
        }
        break;
    case 12:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        Task_Chain(0);
        func_020827a8(2);
        break;
    case 20:
        Task_Chain(0);
        func_020827a8(2);
        break;
    case 255:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        break;
    }
    data_0212c564();
    func_020830ec();
}
