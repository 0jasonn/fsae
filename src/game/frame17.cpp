#include "engine/functions.h"
#include "game/fade_native.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x17 (stageNo 2, room 0): its random blocks.

// Block lists of RandomBlockSet: (x, y) pairs ended by 0xff.
static const u8 blocks0[] = {0x35, 0x26, 0xff};

// Places the blocks of one of two lists, picked at random.
void frame17_native_init(u8 param) {
    if (Random() & 1) {
        RandomBlockSet(nativeInitList_fb76, param);
    } else {
        RandomBlockSet(blocks0, param);
    }
}
