#define data_02171d58 ssel_header_view_of_data_02171d58 // the header declares the same symbol with a different type
#include "engine/functions.h"
#include "global.h"
#include "ui/stagesel_common.h"
#undef data_02171d58

extern u32 data_02134900;

// First bytes of the stage select data (data_02171d58), a small object of its own here: mwcc keeps byte stores to an
// object of at most 4 bytes in front of later loads, but moves the loads over stores to the 0x24-byte SselObjTable.
extern struct {
    u8 unk_00;
    u8 tutorialActive; // nonzero while the tutorial save dialog runs
    u8 tutorialTimer;  // frames left before the tutorial save dialog closes
} data_02171d58;

// stagesel_save_tutorial, 0x02079b74: the first time the first player leaves the tutorial in single player, marks the
// tutorial as done and saves. When the save fails the dialog 0xb is shown for 0x78 frames and the mark is taken back.
int stagesel_save_tutorial(void) {
    int result = 0;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0 && ((u8 *)KnifeApp_getInstance())[0xcb0] == 0 &&
        (gameState.slots[0].flags & 0x100) == 0) {
        gameState.slots[0].flags |= 0x100;
        data_02134900 = 1;
        result = stagesel_save(0);
        if (result == 0) {
            return result;
        }
        if ((u32)(result - 3) <= 1) {
            Task_Chain(0xb);
        } else {
            stagesel_dialogDisp(0xb, 0);
            data_02171d58.tutorialActive = 1;
            data_02171d58.tutorialTimer = 0x78;
            gameState.slots[0].flags &= ~0x100;
        }
    }
    return result;
}
