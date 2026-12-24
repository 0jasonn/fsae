#include "engine/functions.h"
#include "global.h"
#include "ui/stagesel_common.h"
#include "actor/object/ss.h"
#include "actor/object/zeldafade.h"
#include "engine/data_0212c500.h"
#include "engine/data_0212c564.h"
#include "engine/display_state.h"
#include "engine/local_player_index.h"
#include "engine/map_state.h"
#include "knife/comm/commframe_sync.h"
#include "knife/comm/commupdatejoy.h"

// stagesel_move, 0x02079370: per-frame step of the stage select. Opens the pause dialog and the pending demo messages,
// moves the cursor between the stages with the keys and starts the chosen stage.
void stagesel_move(void) {
    s32 dir;
    u32 keys;
    u32 down;
    u32 up;
    s32 prev;
    s32 wait;
    int i;

    if (CommFrameSync() == 0) {
        return;
    }
    CommUpdateJoy();
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance())) {
        for (i = 0; i < gameState.playerCount; i++) {
            if (comWork.recv[i].stageFlag == 1) {
                effectState.scrollWork = 8;
                set_please_wait();
                stagesel_scroll();
                data_0212c564();
                func_020830ec();
                CommFrameUpdate();
                return;
            }
        }
        if (localPlayerIndex == 0) {
            del_please_wait();
        }
    }
    if (playerKeys[0] & 8) {
        SoundReq(0x3e);
        ssel_pause_dialogDisp(0x901, 6, 0);
        stagesel_scroll();
        data_0212c564();
        func_020830ec();
        CommFrameUpdate();
        data_0212c500 = 9;
        data_0212c4dc = 0;
        ssel_char_scr(KNIFE_CURSOR_INDEX());
        return;
    }
    if (!(enemyTypeFlags[localPlayerIndex].flags & 0x100000) && (enemyTypeFlags[localPlayerIndex].flags & 0x40000)) {
        effectState.timer = 0;
        data_0212c4dc = 0;
        effectState.messageIndex = 3;
        data_0212c500 = 8;
        enemyTypeFlags[localPlayerIndex].flags |= 0x100000;
        CommFrameUpdate();
        return;
    }
    if (!(enemyTypeFlags[localPlayerIndex].flags & 0x200000) && (enemyTypeFlags[localPlayerIndex].flags & 0x80000)) {
        effectState.timer = 0;
        data_0212c4dc = 0;
        effectState.messageIndex = 3;
        data_0212c500 = 8;
        enemyTypeFlags[localPlayerIndex].flags |= 0x200000;
        CommFrameUpdate();
        return;
    }
    if (!(enemyTypeFlags[localPlayerIndex].flags & 0x10000) && (enemyTypeFlags[localPlayerIndex].flags & 0x2000)) {
        effectState.timer = 0;
        data_0212c4dc = 0;
        effectState.messageIndex = 4;
        data_0212c500 = 8;
        enemyTypeFlags[localPlayerIndex].flags |= 0x10000;
        CommFrameUpdate();
        return;
    }
    if (!(enemyTypeFlags[localPlayerIndex].flags & 0x20000) && (enemyTypeFlags[localPlayerIndex].flags & 0x4000)) {
        effectState.timer = 0;
        data_0212c4dc = 0;
        effectState.messageIndex = 4;
        data_0212c500 = 8;
        enemyTypeFlags[localPlayerIndex].flags |= 0x20000;
        CommFrameUpdate();
        return;
    }
    if (!(enemyTypeFlags[localPlayerIndex].flags & 0x10) && (enemyTypeFlags[localPlayerIndex].flags & 1)) {
        effectState.timer = 0;
        data_0212c4dc = 0;
        effectState.messageIndex = 6;
        data_0212c500 = 8;
        enemyTypeFlags[localPlayerIndex].flags |= 0x10;
        CommFrameUpdate();
        return;
    }
    if (!(enemyTypeFlags[localPlayerIndex].flags & 0x20) && (enemyTypeFlags[localPlayerIndex].flags & 2)) {
        effectState.timer = 0;
        data_0212c4dc = 0;
        effectState.messageIndex = 7;
        data_0212c500 = 8;
        enemyTypeFlags[localPlayerIndex].flags |= 0x20;
        CommFrameUpdate();
        return;
    }
    if (!(enemyTypeFlags[localPlayerIndex].flags & 0x800) && (enemyTypeFlags[localPlayerIndex].flags & 0x400)) {
        ObjMoveInit();
        ObjWorkPoolClear();
        effectState.timer = 0;
        data_0212c4dc = 0;
        effectState.messageIndex = 0;
        data_0212c500 = 6;
        enemyTypeFlags[localPlayerIndex].flags |= 0xc00;
        func_020845b0(0x06404000, data_02150fa0, 0x4000);
        CommFrameUpdate();
        return;
    }
    if (!(enemyTypeFlags[localPlayerIndex].flags & 0x8000) && (enemyTypeFlags[localPlayerIndex].flags & 0x1000)) {
        ObjMoveInit();
        ObjWorkPoolClear();
        effectState.timer = 0;
        data_0212c4dc = 0;
        effectState.messageIndex = 0;
        data_0212c500 = 7;
        func_020845b0(0x06404000, ((u8 (*)[0x4000])data_02150fa0)[1], 0x4000);
        enemyTypeFlags[localPlayerIndex].flags |= 0x9000;
        CommFrameUpdate();
        return;
    }
    if ((wait = effectState.scrollWork) != 0) {
        effectState.scrollWork = wait - 1;
    } else {
        if (data_02171d58.unk_10 != -1) {
            if (++data_02171d58.unk_10 == 0xc) {
                ssel_char_scr(KNIFE_CURSOR_INDEX());
                data_02171d58.unk_10 = -1;
            }
        }
        prev = ((s8 *)KnifeApp_getInstance())[0xcb0];
        dir = -1;
        if (ObjAnimMoveLine(data_02171d58.unk_08)) {
            keys = playerKeys[0];
            if ((up = keys & 0x40) && (keys & 0x10)) {
                dir = 1;
            } else if ((down = keys & 0x80) && (keys & 0x10)) {
                dir = 3;
            } else if (down && (keys & 0x20)) {
                dir = 5;
            } else if (up && (keys & 0x20)) {
                dir = 7;
            } else if (up) {
                dir = 0;
            } else if (keys & 0x10) {
                dir = 2;
            } else if (down) {
                dir = 4;
            } else if (keys & 0x20) {
                dir = 6;
            }
        }
        switch (KNIFE_CURSOR_INDEX()) {
        case 0:
            switch (dir) {
            case 0:
                if (gameState.slots[0].flags & 0x1000) {
                    KNIFE_CURSOR_INDEX() = 5;
                } else if (effectState.stepIndex != 0) {
                    KNIFE_CURSOR_INDEX() = 6;
                } else {
                    KNIFE_CURSOR_INDEX() = 1;
                }
                break;
            case 6:
            case 7:
                KNIFE_CURSOR_INDEX() = 1;
                break;
            }
            break;
        case 1:
            switch (dir) {
            case 0:
                KNIFE_CURSOR_INDEX() = 3;
                break;
            case 6:
                if (gameState.slots[0].flags & 0x400) {
                    KNIFE_CURSOR_INDEX() = 4;
                } else {
                    KNIFE_CURSOR_INDEX() = 2;
                }
                break;
            case 1:
                if (gameState.slots[0].flags & 0x1000) {
                    KNIFE_CURSOR_INDEX() = 5;
                } else if (effectState.stepIndex != 0) {
                    KNIFE_CURSOR_INDEX() = 6;
                }
                break;
            case 2:
                if (gameState.slots[0].flags & 0x1000) {
                    KNIFE_CURSOR_INDEX() = 5;
                } else {
                    KNIFE_CURSOR_INDEX() = 0;
                }
                break;
            case 3:
            case 4:
                KNIFE_CURSOR_INDEX() = 0;
                break;
            }
            break;
        case 2:
            switch (dir) {
            case 0:
                KNIFE_CURSOR_INDEX() = 3;
                break;
            case 1:
            case 2:
                if (gameState.slots[0].flags & 0x400) {
                    KNIFE_CURSOR_INDEX() = 4;
                } else {
                    KNIFE_CURSOR_INDEX() = 1;
                }
                break;
            }
            break;
        case 3:
            switch (dir) {
            case 2:
                if (effectState.stepIndex != 0) {
                    KNIFE_CURSOR_INDEX() = 6;
                } else if (gameState.slots[0].flags & 0x400) {
                    KNIFE_CURSOR_INDEX() = 4;
                } else {
                    KNIFE_CURSOR_INDEX() = 1;
                }
                break;
            case 3:
                if (gameState.slots[0].flags & 0x400) {
                    KNIFE_CURSOR_INDEX() = 4;
                } else {
                    KNIFE_CURSOR_INDEX() = 1;
                }
                break;
            case 4:
            case 5:
            case 6:
                KNIFE_CURSOR_INDEX() = 2;
                break;
            }
            break;
        case 4:
            switch (dir) {
            case 0:
                KNIFE_CURSOR_INDEX() = 3;
                break;
            case 1:
                if (effectState.stepIndex != 0) {
                    KNIFE_CURSOR_INDEX() = 6;
                }
                break;
            case 2:
            case 3:
            case 4:
                KNIFE_CURSOR_INDEX() = 1;
                break;
            case 6:
                KNIFE_CURSOR_INDEX() = 2;
                break;
            }
            break;
        case 5:
            switch (dir) {
            case 0:
                if (effectState.stepIndex != 0) {
                    KNIFE_CURSOR_INDEX() = 6;
                } else {
                    KNIFE_CURSOR_INDEX() = 3;
                }
                break;
            case 4:
                KNIFE_CURSOR_INDEX() = 0;
                break;
            case 6:
                KNIFE_CURSOR_INDEX() = 1;
                break;
            }
            break;
        case 6:
            switch (dir) {
            case 6:
                KNIFE_CURSOR_INDEX() = 3;
                break;
            case 4:
                if (gameState.slots[0].flags & 0x1000) {
                    KNIFE_CURSOR_INDEX() = 5;
                } else {
                    KNIFE_CURSOR_INDEX() = 0;
                }
                break;
            case 5:
                KNIFE_CURSOR_INDEX() = 1;
                break;
            }
            break;
        }
        if (!KnifeApp_isWirelessMode(KnifeApp_getInstance()) && !(gameState.slots[0].flags & 0x100)) {
            KNIFE_CURSOR_INDEX() = 0;
        } else if (prev != KNIFE_CURSOR_INDEX()) {
            effect_char_load(KNIFE_CURSOR_INDEX(), 0);
            SoundReq(0x3d);
        }
        if ((playerKeys[0] & 1) && (s8)data_02171d58.tutorialActive == 0) {
            data_02134900 = 0;
            if (stagesel_save_tutorial() == 0) {
                SoundReq(0x80010000);
                SoundReq(0x3e);
                SoundReq(0x4d);
                displayState.blendCnt = 0x3fff;
                ZeldaFadeFinish();
                ZeldaFadeSet(mapState.target, 0);
                data_0212c500++;
                ComRequest(5);
            }
        }
        stagesel_save_tutorial_update();
    }
    stagesel_scroll();
    data_0212c564();
    func_020830ec();
    CommFrameUpdate();
}
