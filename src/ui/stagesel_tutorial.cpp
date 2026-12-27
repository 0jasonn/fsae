#define sselObjTable ssel_header_view_of_data_02171d58 // the header declares the same symbol with a different type
#include "engine/functions.h"
#include "global.h"
#include "ui/stagesel_common.h"
#include "knife/app/knife_app.h"
#undef sselObjTable

// First bytes of the stage select data (sselObjTable), a small object of its own here: mwcc keeps byte stores to an
// object of at most 4 bytes in front of later loads, but moves the loads over stores to the 0x24-byte SselObjTable.
extern struct {
    u8 unk_00;
    u8 tutorialActive; // nonzero while the tutorial save dialog runs
    u8 tutorialTimer;  // frames left before the tutorial save dialog closes
} sselObjTable;

// stagesel_save_tutorial, 0x02079b74: the first time the first player leaves the tutorial in single player, marks the
// tutorial as done and saves. When the save fails the dialog 0xb is shown for 0x78 frames and the mark is taken back.
int stagesel_save_tutorial(void) {
    int result = 0;
    if (KnifeApp_isWirelessMode(KnifeApp_getInstance()) == 0 && KnifeApp_getInstance()->stageCursor == 0 &&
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
            sselObjTable.tutorialActive = 1;
            sselObjTable.tutorialTimer = 0x78;
            gameState.slots[0].flags &= ~0x100;
        }
    }
    return result;
}
