#include "engine/functions.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x35 (stageNo 3, room 2): its random blocks.

// Block lists of RandomBlockSet: (x, y) pairs ended by 0xff.
static const u8 blocks0[] = {0xb, 0x2f, 0xc, 0x2f, 0xd, 0x2f, 0xff};
static const u8 blocks1[] = {7, 0x2f, 8, 0x2f, 9, 0x2f, 0xff};
static const u8 blocks2[] = {3, 0x2f, 4, 0x2f, 5, 0x2f, 0xff};

// Sets up an area with random blocks: two of three lists.
void frame35_native_init(u8 param) {
    u8 roll = Random();
    if (roll < 0x55) {
        RandomBlockSet(blocks2, param);
        RandomBlockSet(blocks1, param);
    } else if (roll < 0xaa) {
        RandomBlockSet(blocks2, param);
        RandomBlockSet(blocks0, param);
    } else {
        RandomBlockSet(blocks1, param);
        RandomBlockSet(blocks0, param);
    }
}
