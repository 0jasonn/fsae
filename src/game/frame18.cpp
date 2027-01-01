#include "actor/enemy/rewcell_one.h"
#include "engine/functions.h"
#include "game/fade_native.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x18 (stageNo 2, room 0): its random cells.

// Writes cell x at position pos[0] and cell y at position pos[1] of the lower layer.
static void write_cell(u16 *pos, u16 x, u16 y) {
    RewCellOne(x, pos[0], 0x4000);
    RewCellOne(y, pos[1], 0x4000);
}

// Writes the cells 0x447 and 0x43e (or 0x460 and 0x455) at three places, each picked at random from its alternatives.
void frame18_native_init(u8 param) {
    if (Random() & 1) {
        write_cell(cellPos_c0fe, 0x447, 0x43e);
    } else {
        write_cell(cellPos_c102, 0x447, 0x43e);
    }
    switch (Random() % 3) {
    case 0:
        write_cell(cellPos_c106, 0x447, 0x43e);
        break;
    case 1:
        write_cell(cellPos_c10a, 0x447, 0x43e);
        break;
    case 2:
        write_cell(cellPos_c10e, 0x447, 0x43e);
        break;
    }
    if (Random() & 1) {
        write_cell(cellPos_c112, 0x460, 0x455);
    } else {
        write_cell(cellPos_c116, 0x447, 0x43e);
    }
}
