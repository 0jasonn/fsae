#include "engine/functions.h"
#include "game/fade_native.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x16 (stageNo 2, room 0): its random blocks.

// Places the blocks of one of three lists, picked at random.
void frame16_native_init(u8 param) {
    switch (Random() % 3) {
    case 0:
        RandomBlockSet(nativeInitList_f7c9, param);
        break;
    case 1:
        RandomBlockSet(nativeInitList_f7cc, param);
        break;
    case 2:
        RandomBlockSet(nativeInitList_f7c6, param);
        break;
    }
}
