#include "engine/functions.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x10 (stageNo 2, room 0): its random blocks.

// Block lists of RandomBlockSet: (x, y) pairs ended by 0xff.
static const u8 blocks0[] = {0x38, 0x37, 0x39, 0x37, 0xff};
static const u8 blocks1[] = {0x38, 0x22, 0x39, 0x22, 0xff};
static const u8 blocks2[] = {0x3b, 0x22, 0x3c, 0x22, 0xff};
static const u8 blocks3[] = {0x3b, 0x37, 0x3c, 0x37, 0xff};

// Places the blocks of one list of each of two pairs, picked at random.
void frame10_native_init(u8 param) {
    if (Random() & 1) {
        RandomBlockSet(blocks1, param);
    } else {
        RandomBlockSet(blocks2, param);
    }
    if (Random() & 1) {
        RandomBlockSet(blocks0, param);
    } else {
        RandomBlockSet(blocks3, param);
    }
}
