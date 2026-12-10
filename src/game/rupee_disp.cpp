// ROUND 22 (T4): matched. The ROM re-derives the tile page from data_021361a0[bufferIndex] for the second pointer (q) instead of reusing one page pointer, and stores q[0] rather than page[0x2d8].
#include "engine/functions.h"
#include "engine/cockpit_state.h"
#include "engine/hud_tile_obj.h"
#include "game/cockpit.h"
#include "game/cockpitdata.h"

void rupee_disp(void) {
    u32 rupees;
    u8 digits;
    u16 *page;
    u16 base;
    u16 base1;
    u16 base2;
    u16 *q;

    rupees = cockpitState.rupees;
    if (rupees >= 99999) {
        rupees = 99999;
    }
    if (rupees < 1000) {
        digits = 3;
    } else {
        digits = 4;
        if (rupees >= 10000) {
            digits = 5;
        }
    }
    page = (u16 *)data_021361a0[cockpitState.bufferIndex];
    q = page + 0x2d8;
    q[0] = 0;
    q[0x20] = 0;
    q[1] = 0;
    q[0x21] = 0;
    page = (u16 *)data_021361a0[cockpitState.bufferIndex] + (0x1d - digits) + 0x2c0;
    base = cockpitState.unk_0d == 0 ? 0x201c : data_020cf810[data_0212c4a0.frame / 8];
    base1 = base + 1;
    base2 = base1 + 1;
    page[0] = base;
    page[1] = base1;
    page[0x20] = base2;
    page[0x21] = base2 + 1;
    cockpit_write_rupee((u16 *)data_021361a0[cockpitState.bufferIndex] + 0x2de, rupees, digits, 0x3000);
}
