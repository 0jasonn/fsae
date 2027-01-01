#include "engine/functions.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x4b (stageNo 1, room 3): its random blocks.

// Block lists of RandomBlockSet: (x, y) pairs ended by 0xff.
static const u8 blocks0[] = {0xa, 0x32, 0xb, 0x32, 0xc, 0x32, 0xa, 0x33, 0xb, 0x33, 0xc, 0x33, 0xff};
static const u8 blocks1[] = {4, 0x32, 5, 0x32, 6, 0x32, 4, 0x33, 5, 0x33, 6, 0x33, 0xff};
static const u8 blocks2[] = {0x16, 0x32, 0x17, 0x32, 0x18, 0x32, 0x16, 0x33, 0x17, 0x33, 0x18, 0x33, 0xff};
static const u8 blocks3[] = {0x10, 0x32, 0x11, 0x32, 0x12, 0x32, 0x10, 0x33, 0x11, 0x33, 0x12, 0x33, 0xff};

// Sets up an area with random blocks: three of four lists.
void frame4b_native_init(u8 param) {
    u8 roll = Random();
    if (roll < 0x40) {
        RandomBlockSet(blocks1, 0);
        RandomBlockSet(blocks0, 0);
        RandomBlockSet(blocks3, 0);
    } else if (roll < 0x80) {
        RandomBlockSet(blocks1, 0);
        RandomBlockSet(blocks0, 0);
        RandomBlockSet(blocks2, 0);
    } else if (roll < 0xc0) {
        RandomBlockSet(blocks1, 0);
        RandomBlockSet(blocks3, 0);
        RandomBlockSet(blocks2, 0);
    } else {
        RandomBlockSet(blocks0, 0);
        RandomBlockSet(blocks3, 0);
        RandomBlockSet(blocks2, 0);
    }
}
