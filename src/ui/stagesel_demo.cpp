#include "engine/functions.h"
#include "global.h"
#include "ui/stagesel_common.h"
#include "engine/data_0212c500.h"
#include "engine/data_0212c564.h"
#include "engine/map_state.h"
#include "engine/display_state.h"
#include "actor/object/zeldafade.h"

void stagesel_demo(void) {
    effectState.timer--;
    if (effectState.timer == 0) {
        ZeldaFadeFinish();
        if (effectState.stepIndex != 0) {
            displayState.displayFlags |= 0x4200;
            displayState.winIn = 0x3d3f;
            displayState.winOut = 0x3f;
            displayState.win1H = 0x78;
            displayState.win1V = 0xa0;
            data_02171d58.unk_0c = GetSetWork(0x46, 2, 0);
            data_02171d58.unk_1c = GetSetWork(0x46, 3, 0);
            mapState.target = GetSetWork(0x46, 4, 0);
            effectState.timer = 0x1e;
            data_0212c500 = 3;
        } else {
            ComRequest(5);
            start_select(0);
        }
    }
    data_0212c564();
    func_020830ec();
}
