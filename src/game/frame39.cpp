#include "engine/functions.h"
#include "game/fade_native.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x39 (stageNo 3, room 2): its random blocks.

// Sets up an area with random blocks: three of four lists.
void frame39_native_init(u8 param) {
    switch (Random() & 3) {
    case 0:
        RandomBlockSet(nativeInitList_b69e, param);
        RandomBlockSet(nativeInitList_b6a3, param);
        RandomBlockSet(nativeInitList_b699, param);
        break;
    case 1:
        RandomBlockSet(nativeInitList_b69e, param);
        RandomBlockSet(nativeInitList_b6a3, param);
        RandomBlockSet(nativeInitList_b694, param);
        break;
    case 2:
        RandomBlockSet(nativeInitList_b69e, param);
        RandomBlockSet(nativeInitList_b699, param);
        RandomBlockSet(nativeInitList_b694, param);
        break;
    case 3:
        RandomBlockSet(nativeInitList_b6a3, param);
        RandomBlockSet(nativeInitList_b699, param);
        RandomBlockSet(nativeInitList_b694, param);
        break;
    }
}
