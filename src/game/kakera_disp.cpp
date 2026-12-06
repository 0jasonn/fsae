#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "engine/cockpit_state.h"
#include "game/cockpit.h"

extern u16 data_020cf85a[6];  // tile words of the six-piece kakera frame
extern u8 data_020cf82d[];    // kakera_write source bytes, four per fill level

// Draws the kakera frame (two rows of three tiles) and then the filled pieces for the current fill level.
#pragma opt_propagation off
void kakera_disp(void) {
    u16 *block = (u16 *)(data_021361a0[cockpitState.bufferIndex]);
    u16 *src = data_020cf85a;
    u16 *row = block + 0xb4;
    u32 level;

    row[0] = src[0];
    row[1] = src[1];
    row[2] = src[2];
    row = block + 0x1d4;
    row[0] = src[3];
    row[1] = src[4];
    row[2] = src[5];
    level = cockpitState.kakeraCount;
    if (level <= 4) {
        level = level << 2;
    } else {
        level = 0x10;
    }
    kakera_write(data_020cf82d + level);
    cockpitState.redraw = 1;
}
#pragma opt_propagation reset
