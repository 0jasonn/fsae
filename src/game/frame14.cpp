#include "engine/functions.h"
#include "game/fade_native.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x14 (stageNo 2, room 0): its random blocks.

// Places the blocks of one list of each of two pairs, picked at random.
void frame14_native_init(u8 param) {
    if (Random() & 1) {
        RandomBlockSet(nativeInitList_f23a, param);
    } else {
        RandomBlockSet(nativeInitList_f243, param);
    }
    if (Random() & 1) {
        RandomBlockSet(nativeInitList_f240, param);
    } else {
        RandomBlockSet(nativeInitList_f23d, param);
    }
}
