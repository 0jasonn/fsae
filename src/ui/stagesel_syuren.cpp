#define sselObjTable ssel_header_view_of_data_02171d58 // the header declares the same symbol with its size
#include "engine/functions.h"
#include "engine/obj_move_func.h"
#include "engine/local_player_index.h"
#include "engine/map_state.h"
#include "ui/stagesel_common.h"
#include "knife/comm/commframe_sync.h"
#include "knife/comm/commupdatejoy.h"
#undef sselObjTable

// Unsized on purpose, as in stagesel_scroll.cpp: with the sized declaration mwcc reorders the store of shakeTimer.
extern SselObjTable sselObjTable[];

// stagesel_syuren, 0x0207a3e4. Runs the training message on the stage select screen: loads its pictures, shows the
// four pages one after the other (the frame count of each page is in sselSyurenPageTimes), then the closing dialog.
void stagesel_syuren(void) {
    SselSyurenTimes times = sselSyurenPageTimes;
    if (CommFrameSync() == 0) {
        return;
    }
    CommUpdateJoy();
    comWork.send.stageFlag = 1;
    del_please_wait();
    switch (taskSubStep) {
    case 0:
        if (effectState.timer == 0) {
            SoundReq(0x80020000);
            SoundReq(0x22a);
        }
        if (gameState.slots[localPlayerIndex].flags & 0x800) {
            stagesel_loadsel(0x1c5, 0x2000);
        } else {
            stagesel_loadsel(0x1c4, 0x2000);
        }
        effectState.messageIndex++;
        if (effectState.messageIndex > 2) {
            effectState.messageIndex = 0;
            effectState.timer++;
        }
        if (effectState.timer > 6) {
            effectState.timer = 0;
            effectState.messageIndex = 0;
            taskSubStep++;
        }
        break;
    case 1:
        effectState.timer++;
        if (effectState.timer == 0x1e) {
            effectState.timer = 0;
            taskSubStep++;
            GetSetWork(0x46, 0x18, 0);
            sselObjTable->shakeTimer = 9;
        }
        break;
    case 2:
        effectState.timer++;
        if (effectState.timer == 9) {
            effectState.timer = 0;
            taskSubStep++;
        }
        break;
    case 3:
        effectState.timer++;
        if (effectState.timer == times.frames[effectState.messageIndex]) {
            effectState.timer = 0;
            if (effectState.messageIndex >= 2) {
                GetSetWork(0x46, 0x19, 0);
                GetSetWork(0x46, 0x19, 1);
                GetSetWork(0x46, 0x19, 2);
                GetSetWork(0x46, 0x19, 3);
            }
            if (effectState.messageIndex == 3) {
                effectState.messageIndex++;
                GetSetWork(0x46, 0x18, (u8)effectState.messageIndex);
                GetSetWork(0x46, 0x19, 7);
                sselObjTable->shakeTimer = 9;
                effectState.timer = 0;
                taskSubStep = 4;
            } else {
                effectState.messageIndex++;
                GetSetWork(0x46, 0x18, (u8)effectState.messageIndex);
                sselObjTable->shakeTimer = 9;
                taskSubStep = 2;
            }
        }
        break;
    case 4:
        effectState.timer++;
        if (effectState.timer == 10) {
            if (gameState.slots[localPlayerIndex].flags & 0x800) {
                stagesel_loadsel(0x1c8, 0x2000);
            } else {
                stagesel_loadsel(0x1c7, 0x2000);
            }
        }
        if (effectState.timer == 0x78) {
            effectState.timer = 0;
            taskSubStep = 5;
            if (gameState.slots[localPlayerIndex].counter >= 5) {
                stagesel_dialogDisp(2, 0);
            } else {
                stagesel_dialogDisp(8, 0);
            }
        }
        break;
    case 5:
        effectState.timer++;
        if (effectState.timer == 0xf0) {
            stagesel_dialogDelete();
            effectState.timer = 0;
            if (effectState.stepIndex != 0) {
                GetSetWork(0x46, 2, 0);
                GetSetWork(0x46, 3, 0);
                GetSetWork(0x46, 4, 0);
            }
            start_select(0);
        }
        break;
    }
    mapState.scrollX = 8;
    stagesel_scroll();
    objMoveFunc();
    DrawEntities();
    CommFrameUpdate();
}
