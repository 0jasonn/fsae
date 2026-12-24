#include "engine/functions.h"
#include "engine/data_0212c500.h"
#include "game/eff.h"
#include "ui/stagesel_common.h"

extern u8 data_0212c4f0;         // previous mode (the last nonzero data_0212c4d0)
extern VoidFunc data_02117e98[]; // leave handlers by mode
extern VoidFunc data_02117ec4[]; // enter handlers by mode

// func_020827a8 (0x020827a8, suggested name ChangeMode): runs the leave handler of the current mode (data_0212c4d0,
// 0x7f means none), switches to the requested one and runs its enter handler.
void func_020827a8(s32 mode) {
    u8 previous;

    if (data_0212c4d0 != 0x7f) {
        data_02117e98[data_0212c4d0]();
    }
    previous = data_0212c4d0;
    if (previous != 0) {
        data_0212c4f0 = previous;
    }
    data_0212c508 = data_0212c4d0 = mode;
    if (eff_get_state() != 0) {
        data_0212c4d0 = 0;
    }
    if (data_0212c4d0 != 0x7f) {
        data_02117ec4[data_0212c4d0]();
    }
}
