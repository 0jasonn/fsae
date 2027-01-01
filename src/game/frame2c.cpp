#include "engine/functions.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x2c (stageNo 0, room 1): its random blocks.

// Block lists of RandomBlockSet: (x, y) pairs ended by 0xff.
static const u8 blocks0[] = {0x14, 5, 0xff};
static const u8 blocks1[] = {0x35, 0x19, 0xff};
static const u8 blocks2[] = {0x12, 8, 0xff};
static const u8 blocks3[] = {0x34, 0x1b, 0xff};
static const u8 blocks4[] = {0x39, 0xe, 0xff};

// Sets up an area with random blocks: one of two lists and one of three further ones.
void frame2c_native_init(u8 param) {
    u8 roll = Random();
    if (Random() & 1) {
        RandomBlockSet(blocks0, 0);
    } else {
        RandomBlockSet(blocks2, 0);
    }
    if (roll < 0x55) {
        RandomBlockSet(blocks4, 0);
    } else if (roll < 0xaa) {
        RandomBlockSet(blocks1, 0);
    } else {
        RandomBlockSet(blocks3, 0);
    }
}
