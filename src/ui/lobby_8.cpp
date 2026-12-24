#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/lobby.h"

// Functions in this file: lobby_updateNone (provisional name), update_change_stage

// lobby_updateNone() (0x020b3ea0, provisional name): update step without work, returns 0
s32 lobby_updateNone(void) {
    return 0;
}

// update_change_stage (0x020b3ea8): counts the lobby timer down through the fade to the chosen stage
s32 update_change_stage(void) {
    switch (data_02181860.lobby->unk_39) {
    case 0:
        data_02181860.lobby->timer--;
        if (data_02181860.lobby->timer == 0) {
            subTask_init_bg3(0xf, -1, -1);
            data_02181860.lobby->unk_39 = 5;
            data_02181860.lobby->timer = 0x40;
        }
        break;
    case 5:
        data_02181860.lobby->timer--;
        data_0217d23c.unk_f0 = 0;
        data_0217d23c.unk_f4 = data_02181860.lobby->timer;
        if (data_02181860.lobby->timer == 0) {
            data_02181860.lobby->timer = 0x3c;
            data_02181860.lobby->unk_39 = 10;
            OpeningTaskPrepareFinalize();
            blendRequest.resetValue = -1;
            eff_white_out_init(0x888);
            FadeSet(3, 8);
            SoundReq(0x80040000);
        }
        break;
    case 10:
        data_02181860.lobby->timer--;
        if (data_02181860.lobby->timer == 0) {
            data_02181860.lobby->unk_9c = 5;
        }
        break;
    }
    return 0;
}
