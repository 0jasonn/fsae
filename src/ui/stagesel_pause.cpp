// MATCHED (T2 round 20): ssel_pause_return_to_title 0x0207a8e4. The flag read and the preceding store both go through volatile casts, which keeps the ROM order (store of data_0212c4d4, then ldrb of the closing flag).
// Header proposal: SselObjTable (ui/stagesel_common.h) should name unk_00 as closing and split unk_03[5] into u8 + u16 counter at +4; this file keeps a local struct view until then.
#include "engine/functions.h"
#include "engine/blend_request.h"
#include "engine/disp_reset.h"
#include "engine/display_state.h"
#include "engine/effect_state.h"
#include "engine/local_player_index.h"
#include "engine/palette_buff.h"
#include "engine/player.h"
#include "knife/comm/commframe_sync.h"
#include "knife/comm/commupdatejoy.h"
#include "knife/comm/wireless_manager.h"
#include "knife/comm/wireless_manager_methods.h"
#include "ui/stagesel.h"

// Head of the stage select object table (data_02171d58): the flag byte and the u16 counter at +4.
extern struct {
    u8 closing;
    u8 unk_01[3];
    u16 counter;
} data_02171d58;

void ssel_pause_return_to_title(void) {
    u8 one;
    switch (data_0212c4dc) {
    case 0: {
        int result = stagesel_save(localPlayerIndex);
        if (result == 0) {
            data_0212c4dc++;
            return;
        }
        if ((u32)(result - 3) <= 1) {
            Task_Chain(0xb);
            return;
        }
        stagesel_dialogDisp(0xb, 0);
        data_0212c4dc = 0x64;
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
        data_02171d58.counter = zero;
        data_0212c4dc++;
        break;
    }
    case 2:
        if (CommFrameSync() != 0 && effectState.timer < 0x3c) {
            if (data_02171d58.counter == 8) {
                displayState.blendAlpha = 0;
                displayState.blendCnt = 0;
            }
            data_02171d58.counter++;
            if (blendRequest.blendEnabled != 0) {
                return;
            }
            CommUpdateJoy();
            CommFrameUpdate();
            effectState.timer++;
        } else {
            data_0212c4dc++;
        }
        break;
    case 3: {
        void *manager;
        s32 state;
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
            manager = func_020909c8();
            state = ((Knife::Comm::WirelessManager *)manager)->getState();
            if (func_02090ecc(manager)) {
                return;
            }
            one = 1;
            data_02171d58.closing = one;
            switch (state) {
            case 0:
                break;
            case 3:
            case 0xd:
            case 0xf:
                return;
            case 8:
                Knife_Comm_WirelessManager_turnOff(manager);
                data_0212c4d4 = one;
                return;
            case 0xb:
                data_0212c4d4 = one;
                return;
            default:
                Knife_Comm_WirelessManager_turnOff(manager);
                data_0212c4d4 = 1;
                return;
            }
        }
        DispReset();
        *(u16 *)0x05000000 = 0x6739;
        data_021355a0[0] = 0x6739;
        MessageInitialize();
        TelopInitialize();
        ComInitState();
        *(volatile u8 *)&data_0212c4d4 = 0;
        if (*(volatile u8 *)&data_02171d58.closing == 0) {
            Task_Chain(7);
            subTask_game_start_reload();
            func_020827a8(3);
            data_0212c4dc = 1;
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
        data_0212c4dc = 1;
        break;
    }
}
