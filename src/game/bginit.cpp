#include "engine/functions.h"
#include "engine/bg_cnt_table.h"
#include "global.h"
#include "engine/misc.h"
#include "game/bginit.h"

// Set-up of the background layers.

// Sets up the two map layers (BG display entries and control values), empties the background animation slots and turns
// on bits 9 and 10 of displayFlags.
void BgInit(void) {
    u16 i;
    u32 *slot;

    bgBuffLayer1.disp = &displayState.bg[2];
    bgBuffLayer1.disp->cnt = bgCntTable[0x10];
    bgBuffLayer2.disp = &displayState.bg[1];
    bgBuffLayer2.disp->cnt = bgCntTable[0x11];
    slot = bgAnmSlots;
    for (i = 0; i < 8; i++) {
        *slot = 0;
        slot += 2;
    }
    displayState.displayFlags |= 0x600;
}
