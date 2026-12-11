#include "game/player_flags.h"
#include "engine/functions.h"
#include "engine/misc.h"
#include "engine/data_0212c500.h"
#include "game/scene.h"
#include "global.h"
#include "types.h"
#include "ui/stagesel.h"
#include "actor/object/zeldafade.h"
#include "engine/palette_buff.h"
#include "engine/data_0212c564.h"
#include "engine/disp_reset.h"
#include "engine/effect_state.h"
#include "engine/player.h"
#include "ui/stagesel_common.h"
#include "knife/comm/commframe_sync.h"
#include "knife/comm/commupdatejoy.h"

// Stage select exit: stagesel_save_tutorial_update, stagesel_exit.

// Counts down the tutorial save dialog and, when it ends, closes the dialog and starts the next phase
void stagesel_save_tutorial_update(void) {
    if ((s8)data_02171d58.tutorialActive == 0) {
        return;
    }
    data_02171d58.tutorialTimer = (u8)((s8)data_02171d58.tutorialTimer - 1);
    if ((s8)data_02171d58.tutorialTimer != 0) {
        return;
    }
    stagesel_dialogDelete();
    SoundReq(0x80010000);
    SoundReq(0x3e);
    SoundReq(0x4d);
    displayState.blendCnt = 0x3fff;
    ZeldaFadeFinish();
    ZeldaFadeSet(mapState.target, 0);
    data_0212c500++;
    ComRequest(5);
}

// stagesel_exit, 0x02079cc0. Stage select frame while the exit fade runs: once the fade has finished the scene is
// reset, the game mode and the player-count flag are taken from the cursor's stage and the next task is chained.
void stagesel_exit(void) {
    u8 zero;

    if (CommFrameSync() == 0) {
        return;
    }
    CommUpdateJoy();
    if (ZeldaFadeFlagGet() != 0) {
        DispReset();
        zero = 0;
        *(u16 *)0x05000000 = zero;
        data_021355a0[0] = zero;
        ObjMoveInit();
        ObjWorkPoolClear();
        func_0202809c();
        ZeldaFadeFinish();
        *(u16 *)0x05000000 = zero;
        data_021355a0[0] = zero;
        gameState.unk_01 = data_02116720[((u8 *)KnifeApp_getInstance())[0xcb0]];
        if (((u8 *)KnifeApp_getInstance())[0xcb0] == 0) {
            zero = 1;
        }
        gameState.active = zero;
        if (gameState.unk_01 == 2 && effectState.stepIndex >= 1) {
            Task_Chain(3);
        } else if ((u8)(gameState.unk_01 + 0xfb) <= 1) {
            Task_Chain(3);
        } else {
            Task_Chain(2);
        }
        if (data_0212c4e4 != 3) {
            func_020827a8(6);
        }
    }
    stagesel_scroll();
    data_0212c564();
    func_020830ec();
    CommFrameUpdate();
}
