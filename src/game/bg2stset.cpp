#include "engine/functions.h"
#include "engine/bg_cnt_table.h"
#include "engine/misc.h"

extern "C" void func_0208ae14(void);

// bg2StSet, 0x02057494. In the modes that use the second background (0, 1, 2 and 6) it takes the scroll value from
// the background table, sets the map mode byte to 0xc and turns display bit 0x800 on.
void bg2StSet(void) {
    switch (gameState.stageNo) {
    case 0:
    case 1:
    case 2:
    case 6:
        mapState.unk_08 = 0xc;
        displayState.bg[3].cnt = bgCntTable[0x13];
        displayState.displayFlags |= 0x800;
        func_0208ae14();
        break;
    }
}
