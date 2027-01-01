#include "engine/functions.h"
#include "game/scene.h"
#include "global.h"

// Volcano (kazan) room 2A1 (room parts 0x7e, 0x8f and 0xa0): its random blocks.

// Block positions for RandomBlockSet: (column, row | 0x80 flag) pairs, ended by a 0xff column
static const u8 blocks_set[] = {15, 14, 19, 23, 0xff};
static const u8 blocks_clear[] = {7, 23, 17, 14, 0xff};

// Volcano (kazan) set-up 2A1: places the blocks of one of two position lists, picked at random.
void Init_Kazan2A1(void) {
    if ((Random() & 1) != 0) {
        RandomBlockSet(blocks_set, 1);
    } else {
        RandomBlockSet(blocks_clear, 1);
    }
}
