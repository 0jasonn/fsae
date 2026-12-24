#include "engine/functions.h"
#include "engine/data_0212c564.h"
#include "engine/local_player_index.h"
#include "sdk/gx/g2.h"
#include "ui/stagesel_common.h"
#include "knife/comm/commframe_sync.h"
#include "knife/comm/commupdatejoy.h"

// stagesel_omoide, 0x02079dcc. Stage select frame of the "memories" (omoide) sequence: loads its pictures, builds the
// scene object by object, blends it in and shows the closing dialog.
void stagesel_omoide(void) {
    if (CommFrameSync() == 0) {
        return;
    }
    CommUpdateJoy();
    comWork.send.stageFlag = 1;
    del_please_wait();
    switch (data_0212c4dc) {
    case 0:
        if (effectState.timer == 0) {
            SoundReq(0x80020000);
            SoundReq(0x22b);
        }
        if (enemyTypeFlags[localPlayerIndex].flags & 0x8000) {
            stagesel_loadsel(0x1c7, 0x2000);
        } else {
            stagesel_loadsel(0x1c4, 0x2000);
        }
        effectState.messageIndex++;
        if (effectState.messageIndex > 2) {
            effectState.messageIndex = 0;
            effectState.timer++;
        }
        if (effectState.timer > 7) {
            GetSetWork(0x46, 0x1a, 0);
            effectState.timer = 0;
            effectState.messageIndex = 0;
            data_0212c4dc++;
        }
        break;
    case 1:
        effectState.timer++;
        if (effectState.timer == 0x1e) {
            effectState.timer = 0;
            data_0212c4dc++;
        }
        break;
    case 2:
        effectState.timer++;
        if (effectState.timer == 0x1e) {
            effectState.timer = 0;
            data_0212c4dc++;
        }
        break;
    case 3:
        effectState.timer++;
        if (effectState.timer > 0x1e) {
            effectState.timer = 0x14;
            if (effectState.messageIndex > 2) {
                effectState.timer = 0;
                effectState.messageIndex = 0;
                data_0212c4dc++;
            } else {
                effectState.messageIndex++;
                GetSetWork(0x46, 0x1b, (u8)effectState.messageIndex);
            }
        }
        break;
    case 4:
        effectState.timer++;
        if (effectState.timer > 10) {
            effectState.timer = 0;
            // written the other way round from case 3; with the same form the compiler merges the two calls
            if (effectState.messageIndex <= 2) {
                effectState.messageIndex++;
                GetSetWork(0x46, 0x1b, (u8)effectState.messageIndex);
                break;
            }
            effectState.timer = 0;
            effectState.messageIndex = 0;
            data_0212c4dc++;
        }
        break;
    case 5:
        effectState.timer++;
        if (effectState.timer > 0x1e) {
            effectState.timer = 0;
            effectState.messageIndex = 0;
            data_0212c4dc++;
        }
        break;
    case 6:
        effectState.timer++;
        if (effectState.timer > 8) {
            effectState.messageIndex++;
            effectState.timer = 0;
            if (effectState.messageIndex > 5) {
                effectState.timer = 0;
                effectState.messageIndex = 0;
                data_0212c4dc++;
            }
        }
        break;
    case 7:
        effectState.timer++;
        if (effectState.timer > 8) {
            GetSetWork(0x46, 0x1c, 0);
            GetSetWork(0x46, 0x1f, 0);
            GetSetWork(0x46, 0x1d, 0);
            GetSetWork(0x46, 0x1d, 3);
            GetSetWork(0x46, 0x1e, 0);
            effectState.timer = 0;
            effectState.messageIndex = 0;
            data_0212c4dc++;
        }
        break;
    case 8:
        effectState.messageIndex++;
        if (effectState.messageIndex % 8 == 0) {
            effectState.timer++;
            if (effectState.timer > 5) {
                effectState.timer = 0;
            }
        }
        GetSetWork(0x46, 0x1d, 0);
        if (effectState.messageIndex >= 0x1e) {
            GetSetWork(0x46, 0x1c, 1);
            GetSetWork(0x46, 0x1f, 1);
            GetSetWork(0x46, 0x1d, 1);
            GetSetWork(0x46, 0x1d, 4);
            GetSetWork(0x46, 0x1e, 1);
            effectState.timer = 0;
            effectState.messageIndex = 0;
            data_0212c4dc++;
        }
        break;
    case 9:
        effectState.timer = 0;
        GetSetWork(0x46, 0x1d, 0);
        GetSetWork(0x46, 0x1d, 1);
        effectState.messageIndex++;
        if (effectState.messageIndex >= 0x1e) {
            GetSetWork(0x46, 0x1c, 2);
            GetSetWork(0x46, 0x1f, 2);
            GetSetWork(0x46, 0x1d, 2);
            GetSetWork(0x46, 0x1d, 5);
            GetSetWork(0x46, 0x1e, 2);
            effectState.timer = 0;
            effectState.messageIndex = 0;
            data_0212c4dc++;
        }
        break;
    case 10:
        effectState.timer = 0;
        GetSetWork(0x46, 0x1d, 0);
        GetSetWork(0x46, 0x1d, 1);
        GetSetWork(0x46, 0x1d, 2);
        effectState.messageIndex++;
        if (effectState.messageIndex > 0x1e) {
            u32 flag = enemyTypeFlags[localPlayerIndex].flags & 0x8000;
            if (flag == 0) {
                stagesel_loadsel(0x1c5, 0x2000);
            } else if (flag != 0) {
                stagesel_loadsel(0x1c8, 0x2000);
            }
            effectState.timer = 0;
            effectState.messageIndex = 0;
            data_0212c4dc++;
        }
        break;
    case 11:
        G2x_SetBlendAlpha_((void *)0x04000050, 0x10, 0xe, 0x10 - effectState.messageIndex, 0x10);
        effectState.messageIndex++;
        if (effectState.messageIndex >= 0x10) {
            GetSetWork(0x46, 0x20, 0);
            effectState.timer = 0;
            effectState.messageIndex = 0;
            data_0212c4dc++;
        }
        break;
    case 12:
        G2x_SetBlendAlpha_((void *)0x04000050, 0x10, 0xe, 0, 0x10);
        effectState.messageIndex++;
        if (effectState.messageIndex >= 0x3c) {
            data_0212c4dc++;
            effectState.timer = 0;
            effectState.messageIndex = 0;
            ObjMoveInit();
            ObjWorkPoolClear();
            stagesel_dialogDisp(1, 0);
        }
        break;
    case 13:
        effectState.messageIndex++;
        if (effectState.messageIndex >= 0xf0) {
            stagesel_dialogDelete();
            if (effectState.stepIndex != 0) {
                GetSetWork(0x46, 2, 0);
                GetSetWork(0x46, 3, 0);
                GetSetWork(0x46, 4, 0);
            }
            start_select(0);
        }
        break;
    }
    data_0212c564();
    func_020830ec();
    CommFrameUpdate();
}
