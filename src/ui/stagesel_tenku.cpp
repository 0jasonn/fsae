// Matching note: The decrement of data_021349e6 goes through a pointer local declared in the case; the explicit (s16 *) cast on the address is needed (without it, or with the direct `data_021349e6 -= 4`, address and value swap registers).
#include "engine/functions.h"
#include "global.h"
#include "ui/stagesel_common.h"
#include "engine/data_0212c500.h"
#include "engine/data_0212c564.h"
#include "engine/display_state.h"
#include "engine/local_player_index.h"

extern s16 data_021349e6;

void stagesel_tenku(void) {
    switch (data_0212c4dc) {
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
            data_0212c4dc++;
        }
        break;
    case 1:
        if (effectState.tenkuScroll > 0) {
            s16 *scrollPtr = (s16 *)&data_021349e6;
            *scrollPtr -= 4;
        } else {
            effectState.tenkuScroll = 0;
            displayState.displayFlags &= 0xbfff;
            data_0212c4dc++;
            effectState.timer = 0x1e;
        }
        break;
    case 2:
        if (--effectState.timer == 0) {
            if ((enemyTypeFlags[localPlayerIndex].flags & 0x400000) == 0) {
                effectState.timer = 0;
                data_0212c4dc = 0;
                effectState.messageIndex = 0;
                data_0212c500 = 8;
                enemyTypeFlags[localPlayerIndex].flags |= 0x400000;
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
    data_0212c564();
    func_020830ec();
}
