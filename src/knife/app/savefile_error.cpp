#include "engine/functions.h"
#include "global.h"
#include "engine/backup_media.h"
#include "engine/blend_request.h"
#include "engine/data_0212c564.h"
#include "engine/effect_state.h"
#include "game/keyread.h"
#include "knife/subtask/game_start.h"
#include "sdk/mi/mi_memory.h"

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
