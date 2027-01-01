#include "engine/functions.h"
#include "game/fade_native.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x49 (stageNo 1, room 3): its random blocks.

// Sets up an area with random blocks: two of three lists.
void frame49_native_init(u8 param) {
    switch (Random() % 3) {
    case 0:
        RandomBlockSet(nativeInitList_6f52, param);
        RandomBlockSet(nativeInitList_6f5c, param);
        break;
    case 1:
        RandomBlockSet(nativeInitList_6f52, param);
        RandomBlockSet(nativeInitList_6f57, param);
        break;
    case 2:
        RandomBlockSet(nativeInitList_6f5c, param);
        RandomBlockSet(nativeInitList_6f57, param);
        break;
    }
}
