// Matching note: The decrement of data_021349e6 goes through a pointer local declared in the case; the explicit (s16 *) cast on the address is needed (without it, or with the direct `data_021349e6 -= 4`, address and value swap registers).
#include "engine/functions.h"
#include "global.h"
#include "ui/stagesel_common.h"
#include "engine/task_state.h"
#include "engine/obj_move_func.h"
#include "engine/display_state.h"
#include "engine/local_player_index.h"

extern s16 data_021349e6;

// Stage select step that brings in the sky stage (tenku = sky): waits, scrolls it in, then the first time goes to the
// message step, later straight to the selection.
void stagesel_tenku(void) {
    switch (taskSubStep) {
    case 0:
        if (--effectState.timer == 0) {
            u8 i;
            u32 count = gameState.playerCount;
            for (i = 0; i < count; i++) {
                if ((*(u32 *)((u8 *)&gameState + localPlayerIndex * 8 + 0x28) & 8) == 0) {
                    break;
                }
            }
            if (i != count) {
                SoundReq(0x20);
            }
            taskSubStep++;
        }
        break;
    case 1:
        if (effectState.tenkuScroll > 0) {
            s16 *scrollPtr = (s16 *)&data_021349e6;
            *scrollPtr -= 4;
        } else {
            effectState.tenkuScroll = 0;
            displayState.displayFlags &= 0xbfff;
            taskSubStep++;
            effectState.timer = 0x1e;
        }
        break;
    case 2:
        if (--effectState.timer == 0) {
            if ((gameState.slots[localPlayerIndex].flags & 0x400000) == 0) {
                effectState.timer = 0;
                taskSubStep = 0;
                effectState.messageIndex = 0;
                taskStep = 8;
                gameState.slots[localPlayerIndex].flags |= 0x400000;
                ComRequest(5);
            } else {
                ComRequest(5);
                start_select(0);
                return;
            }
        }
        break;
    case 3:
        if (--effectState.timer == 0) {
            ComRequest(5);
            start_select(0);
            return;
        }
        break;
    }
    stagesel_scroll();
    objMoveFunc();
    DrawEntities();
}
