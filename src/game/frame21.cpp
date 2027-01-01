#include "engine/functions.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x21 (stageNo 0, room 1): its random blocks.

// Block lists of RandomBlockSet: (x, y) pairs ended by 0xff.
static const u8 blocks0[] = {0x19, 0x99, 0xff};
static const u8 blocks1[] = {0x19, 0x91, 0xff};
static const u8 blocks2[] = {0x2d, 0x3a, 0x2d, 0x3b, 0x2d, 0x3c, 0xff};
static const u8 blocks3[] = {0x19, 0xa9, 0xff};
static const u8 blocks4[] = {0x2d, 0x36, 0x2d, 0x37, 0x2d, 0x38, 0xff};
static const u8 blocks5[] = {0x19, 0xa1, 0xff};

// Sets up an area with random blocks: one list of each of three pairs.
void frame21_native_init(u8 param) {
    if (Random() & 1) {
        RandomBlockSet(blocks1, param);
    } else {
        RandomBlockSet(blocks0, param);
    }
    if (Random() & 1) {
        RandomBlockSet(blocks5, param);
    } else {
        RandomBlockSet(blocks3, param);
    }
    if (Random() & 1) {
        RandomBlockSet(blocks4, param);
    } else {
        RandomBlockSet(blocks2, param);
    }
}
