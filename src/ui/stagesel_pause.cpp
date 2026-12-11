#define data_02171d58 ssel_header_view_of_data_02171d58 // the header declares the same symbol with a different type
#include "engine/functions.h"
#include "engine/data_0212c564.h"
#include "ui/stagesel_common.h"
#include "knife/comm/commframe_sync.h"
#include "knife/comm/commupdatejoy.h"
#include "engine/blend_request.h"
#include "engine/disp_reset.h"
#include "engine/display_state.h"
#include "engine/effect_state.h"
#include "engine/local_player_index.h"
#include "engine/palette_buff.h"
#include "engine/player.h"
#include "knife/comm/wireless_manager.h"
#include "knife/comm/wireless_manager_methods.h"
#include "ui/stagesel.h"
#include "engine/data_0212c500.h"
#undef data_02171d58

// Head of the stage select object table (data_02171d58): the flag byte and the u16 counter at +4. SselObjTable in
// ui/stagesel_common.h does not name these fields yet, so this file keeps a local view of the symbol.
extern struct {
    u8 closing;
    u8 unk_01[3];
    u16 counter;
} data_02171d58;

// Stage select pause: stagesel_message, ssel_pause_return_to_title, stagesel_dialog.

// stagesel_message, 0x0207a790. Stage select message sequence: data_0212c4dc 0 opens the message, 1 waits for the
// message frames to finish and then starts the selection. Runs once per frame.
void stagesel_message(void) {
    SselMessageTimes times = data_020dc690;
    if (CommFrameSync() == 0) {
        return;
    }
    CommUpdateJoy();
    comWork.send.stageFlag = 1;
    del_please_wait();
    switch (data_0212c4dc) {
    case 0:
        stagesel_dialogDisp((u8)effectState.messageIndex, 0);
        data_0212c4dc++;
        break;
    case 1:
        effectState.timer = effectState.timer + 1;
        if (effectState.timer == times.frames[effectState.messageIndex]) {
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
    data_0212c564();
    func_020830ec();
    CommFrameUpdate();
}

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

// stagesel_dialog, 0x0207abb4. Stage select dialog, once per frame. data_0212c4dc 0 waits for the answer of the
// selection dialog (data_02171d7c), 1 waits for the confirmation in the pause dialog.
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
    Knife_Message_selectionDialog_update(data_02171d7c);
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0 || localPlayerIndex == 0) {
        ssel_pause_dialogUpdate();
    }
    stagesel_scroll();
    data_0212c564();
    func_020830ec();
    CommFrameUpdate();
    switch (data_0212c4dc) {
    case 0:
        if (Knife_Message_selectionDialog_getResult(data_02171d7c) == 2) {
            data_0212c500 = 4;
            return;
        }
        if (Knife_Message_selectionDialog_getResult(data_02171d7c) != 1) {
            return;
        }
        if ((s8)data_02171d7c[4] == 0) {
            data_0212c500 = 4;
            return;
        }
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) != 0) {
            ssel_pause_dialogDisp(0x900, 4, 0);
        } else {
            ssel_pause_dialogDisp(0x8ff, 6, 0);
        }
        data_0212c4dc = 1;
        return;
    case 1:
        if (Knife_Message_selectionDialog_getResult(data_02171d7c) == 2) {
            ssel_pause_dialogDisp(0x901, 6, 0);
            data_0212c4dc = 0;
            return;
        }
        if (Knife_Message_selectionDialog_getResult(data_02171d7c) != 1) {
            return;
        }
        if ((s8)data_02171d7c[4] == 0) {
            ssel_pause_dialogDisp(0x901, 6, 0);
            data_0212c4dc = 0;
            return;
        }
        data_0212c500 = 0xa;
        data_0212c4dc = 0;
        SoundReq(0x80040000);
        return;
    }
}
