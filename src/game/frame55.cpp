#include "engine/functions.h"
#include "game/fade_native.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x55 (stageNo 1, room 3): its random blocks.

// Block lists of RandomBlockSet: (x, y) pairs ended by 0xff.
static const u8 blocks0[] = {0x15, 0x18, 0x15, 0x21, 0x16, 0x29, 0x16, 0x2b, 0x15, 0x33, 0xff};
static const u8 blocks1[] = {0x16, 0x19, 0x15, 0x21, 0x15, 0x2a, 0x15, 0x33, 0xff};
static const u8 blocks2[] = {0x15, 0x18, 0x16, 0x20, 0x16, 0x22, 0x15, 0x2a, 0x15, 0x33, 0xff};
static const u8 blocks3[] = {0x15, 0x18, 0x15, 0x21, 0x15, 0x2a, 0x16, 0x32, 0xff};

// Sets up an area with random blocks: one of four lists and one list of each of three pairs.
void frame55_native_init(u8 param) {
    switch (Random() & 3) {
    case 0:
        RandomBlockSet(blocks1, param);
        break;
    case 1:
        RandomBlockSet(blocks2, param);
        break;
    case 2:
        RandomBlockSet(blocks0, param);
        break;
    case 3:
        RandomBlockSet(blocks3, param);
        break;
    }
    if (Random() & 1) {
        RandomBlockSet(nativeInitList_9349, param);
    } else {
        RandomBlockSet(nativeInitList_9364, param);
    }
    if (Random() & 1) {
        RandomBlockSet(nativeInitList_935b, param);
    } else {
        RandomBlockSet(nativeInitList_9352, param);
    }
    if (Random() & 1) {
        RandomBlockSet(nativeInitList_9340, param);
    } else {
        RandomBlockSet(nativeInitList_932e, param);
    }
}
