#include "engine/functions.h"
#include "engine/bg_cnt_table.h"
#include "game/multiplay_main.h"
#include "engine/blend_request.h"
#include "engine/obj_move_func.h"
#include "engine/disp_reset.h"
#include "engine/frame_counter.h"
#include "engine/palette_buff.h"
#include "engine/player.h"
#include "engine/scr.h"
#include "engine/misc.h"
#include "game/bganm_api.h"
#include "knife/app/knife_hud.h"
#include "knife/message/knife_hud.h"
#include "global.h"

// multiplay_gameover() (0x02048948): game over scene of the multiplay mode. State 0 counts down and fades out,
// state 1 rebuilds the display and shows the game over banner, state 2 waits for the banner and fades out, state 3
// returns to the task chain.
void multiplay_gameover(void) {
    u8 *app;
    int i;

    app = (u8 *)KnifeApp_getInstance();
    playerKeys[0] = playerKeys[1] = playerKeys[2] = playerKeys[3] = 0;
    playerKeysPrev[0] = playerKeysPrev[1] = playerKeysPrev[2] = playerKeysPrev[3] = 0;
    frameCounter.frame++;
    switch (taskSubStep) {
    case 0:
        frameCounter.stopRequest &= 3;
        if (frameCounter.timer-- == 0) {
            FadeSet(1, 8);
            ChangeSubTask(8);
            taskSubStep++;
        }
        objMoveFunc();
        ScrollMove();
        BgAnm();
        func_0208309c();
        Cockpit();
        DrawEntities();
        VGroupManager();
        return;
    case 1:
        ((Knife::Hud::HudManager *)(app + 0x1f8))->update(drawBufferIndex);
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        DispReset();
        *(u16 *)0x05000000 = 0;
        mainPaletteBuffer[0] = 0;
        ObjWorkPoolClear();
        ObjMoveInit();
        VGroupInit();
        InitObjColor();
        MessageInitialize();
        MIi_CpuClearFast(0, (void *)0x6001000, 0x800);
        CgLoad(2);
        CgLoad(0x15);
        DataLoad(0x1b);
        *(u16 *)0x05000000 = 0;
        mainPaletteBuffer[0] = 0;
        displayState.displayFlags = 0x1240;
        displayState.bg[1].cnt = bgCntTable[0x15];
        displayState.bg[1].scrollY = 0;
        displayState.bg[1].scrollX = displayState.bg[1].scrollY;
        if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0) {
            for (i = 0; i < 2; i++) {
                Entity *e = Set55_Create((u8)i);
                e->spriteSettings.draw = 2;
                e->spriteSettings.oamPriority = 0;
                e->x.HALF.HI = i * 0x14 + 0x76;
                e->y.HALF.HI = (i << 4) + 0x98;
                playerWork[i].state = 6;
                playerWork[i].stateTimer = 1;
            }
        } else {
            Entity *e = Set55_Create(frameCounter.stopRequest);
            e->spriteSettings.draw = 2;
            e->spriteSettings.oamPriority = 0;
            e->x.HALF.HI = 0x80;
            e->y.HALF.HI = 0xa0;
            playerWork[frameCounter.stopRequest].state = 6;
            playerWork[frameCounter.stopRequest].stateTimer = 1;
        }
        ((Knife::Hud::HudManager *)(app + 0x1f8))->setStateOne();
        Knife_Hud_HudManager_startGameOverAnim((Knife::Hud::HudManager *)(app + 0x1f8));
        frameCounter.timer = 0x1e0;
        taskSubStep = taskSubStep + 1;
        soundReqBlocked = 0;
        SoundReq(0x800b01a0);
        FadeSet(0, 8);
        return;
    case 2:
        CgLoad(2);
        CgLoad(0x15);
        ((Knife::Hud::HudManager *)(app + 0x1f8))->update(drawBufferIndex);
        objMoveFunc();
        DrawEntities();
        VGroupManager();
        if (blendRequest.blendEnabled == 0) {
            frameCounter.timer--;
            if (frameCounter.timer == 0) {
                FadeSet(3, 8);
                taskSubStep = taskSubStep + 1;
            }
        }
        return;
    case 3:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        SoundReq(0x80040000);
        DispReset();
        ObjWorkPoolClear();
        ObjMoveInit();
        Task_Chain(5);
        return;
    }
}
