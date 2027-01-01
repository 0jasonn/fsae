#include "engine/functions.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x5b (stageNo 1, room 3): its random blocks.

// Block lists of RandomBlockSet: (x, y) pairs ended by 0xff.
static const u8 blocks0[] = {0x3a, 0x3b, 0xff};
static const u8 blocks1[] = {0x3c, 0x3b, 0xff};
static const u8 blocks2[] = {0x36, 0x3b, 0xff};
static const u8 blocks3[] = {0x38, 0x3b, 0xff};

// Sets up an area with random blocks: two of four lists.
void frame5b_native_init(u8 param) {
    switch (Random() % 6) {
    case 0:
        RandomBlockSet(blocks2, param);
        RandomBlockSet(blocks3, param);
        break;
    case 1:
        RandomBlockSet(blocks2, param);
        RandomBlockSet(blocks0, param);
        break;
    case 2:
        RandomBlockSet(blocks2, param);
        RandomBlockSet(blocks1, param);
        break;
    case 3:
        RandomBlockSet(blocks3, param);
        RandomBlockSet(blocks0, param);
        break;
    case 4:
        RandomBlockSet(blocks3, param);
        RandomBlockSet(blocks1, param);
        break;
    case 5:
        RandomBlockSet(blocks0, param);
        RandomBlockSet(blocks1, param);
        break;
    }
}
