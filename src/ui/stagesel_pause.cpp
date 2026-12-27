#define sselObjTable ssel_header_view_of_data_02171d58 // the header declares the same symbol with a different type
#include "engine/functions.h"
#include "engine/obj_move_func.h"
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
#include "engine/task_state.h"
#undef sselObjTable

// Head of the stage select object table (sselObjTable): the flag byte and the u16 counter at +4. SselObjTable in
// ui/stagesel_common.h does not name these fields yet, so this file keeps a local view of the symbol.
extern struct {
    u8 closing;
    u8 unk_01[3];
    u16 counter;
} sselObjTable;

// Stage select pause: stagesel_message, ssel_pause_return_to_title, stagesel_dialog.

// stagesel_message, 0x0207a790. Stage select message sequence: taskSubStep 0 opens the message, 1 waits for the
// message frames to finish and then starts the selection. Runs once per frame.
void stagesel_message(void) {
    SselMessageTimes times = sselMessageTimes;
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
        sselObjTable.counter = zero;
        taskSubStep++;
        break;
    }
    case 2:
        if (CommFrameSync() != 0 && effectState.timer < 0x3c) {
            if (sselObjTable.counter == 8) {
                displayState.blendAlpha = 0;
                displayState.blendCnt = 0;
            }
            sselObjTable.counter++;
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
            sselObjTable.closing = one;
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
        if (*(volatile u8 *)&sselObjTable.closing == 0) {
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
