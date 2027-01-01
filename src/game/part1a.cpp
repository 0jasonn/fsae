#include "engine/functions.h"
#include "game/part_native_init.h"
#include "game/scene.h"
#include "global.h"

// Room part 0x1a, for 3 players: its random blocks.

// Block positions for RandomBlockSet: (column, row | 0x80 flag) pairs, ended by a 0xff column
static const u8 blocks_clear[] = {22, 135, 23, 135, 0xff};
static const u8 blocks_set[] = {20, 132, 20, 133, 0xff};

// Places the blocks of one of two position lists, picked at random.
void part1a_native_init(u8 param) {
    if ((Random() & 1) != 0) {
        RandomBlockSet(blocks_set, param);
    } else {
        RandomBlockSet(blocks_clear, param);
    }
}
