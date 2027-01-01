#include "engine/functions.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x29 (stageNo 0, room 1): its random blocks.

// Block lists of RandomBlockSet: (x, y) pairs ended by 0xff.
static const u8 blocks0[] = {0x36, 0x24, 0xff};
static const u8 blocks1[] = {0x36, 0x2a, 0xff};
static const u8 blocks2[] = {0x2a, 0x24, 0xff};
static const u8 blocks3[] = {0x30, 0x2a, 0xff};
static const u8 blocks4[] = {0x2a, 0x2a, 0xff};

// Sets up an area with random blocks: one of two lists and one of three.
void frame29_native_init(u8 param) {
    u8 roll = Random();
    if (Random() & 1) {
        RandomBlockSet(blocks2, 0);
    } else {
        RandomBlockSet(blocks0, 0);
    }
    if (roll < 0x55) {
        RandomBlockSet(blocks4, 0);
    } else if (roll < 0xaa) {
        RandomBlockSet(blocks3, 0);
    } else {
        RandomBlockSet(blocks1, 0);
    }
}
