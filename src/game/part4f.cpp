#include "engine/functions.h"
#include "game/part_native_init.h"
#include "game/scene.h"
#include "global.h"

// Room part 0x4f, for 2 players: its random blocks.

// Block positions for RandomBlockSet: (column, row | 0x80 flag) pairs, ended by a 0xff column
static const u8 blocks_set[] = {12, 17, 0xff};
static const u8 blocks_high[] = {12, 21, 0xff};
static const u8 blocks_mid[] = {12, 19, 0xff};

// Places the blocks of one of three position lists, picked at random.
void part4f_native_init(u8 param) {
    u8 roll = Random();
    if (roll < 0x55) {
        RandomBlockSet(blocks_set, param);
    } else if (roll < 0xaa) {
        RandomBlockSet(blocks_mid, param);
    } else {
        RandomBlockSet(blocks_high, param);
    }
}
