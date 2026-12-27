#include "engine/functions.h"
#include "engine/obj_move_func.h"
#include "global.h"
#include "engine/blend_request.h"
#include "types.h"
#include "knife/app/knife_hud.h"

#include "engine/vblank_request.h"
#include "engine/effect_state.h"
#include "game/keyread.h"
#include "knife/app/knife_app.h"

void terminateInfo_move(void) {
    KnifeApp *app;
    EffectState *block;
    u16 timer;

    app = KnifeApp_getInstance();
    switch (taskSubStep) {
    case 0:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        block = &effectState;
        timer = block->timer;
        if (timer != 0) {
            timer = timer - 1;
            block->timer = timer;
            if (block->timer == 0) {
                app->hud.setStateThree();
            }
        } else {
            app->hud.update(drawBufferIndex);
            if ((keysPressed & 1) != 0) {
                SoundReq(0x3e);
                FadeSet(3, 8);
                eff_white_out_init(0x888);
                taskSubStep++;
                block->timer = 4;
            }
        }
        break;
    case 1:
        if (blendRequest.blendEnabled != 0) {
            return;
        }
        timer = effectState.timer;
        if (timer != 0) {
            timer = timer - 1;
            effectState.timer = timer;
            if (effectState.timer == 0) {
                Task_Chain(7);
                subTask_game_start_reload();
                ChangeSubTask(3);
                taskSubStep = 1;
            }
        }
        break;
    }
    objMoveFunc();
    DrawEntities();
}
