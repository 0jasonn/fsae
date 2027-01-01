#include "actor/enemy/enemycommon.h"
#include "engine/functions.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x1f (stageNo 0, room 1): its random blocks.

// Sets up an area with random blocks: two of nativeInitListH, I and J, and nativeInitListF or G.
void frame1f_native_init(u8 param) {
    u32 m = Random() % 3;
    switch (m) {
    case 0:
        RandomBlockSet(nativeInitListJ, param);
        RandomBlockSet(nativeInitListH, param);
        break;
    case 1:
        RandomBlockSet(nativeInitListJ, param);
        RandomBlockSet(nativeInitListI, param);
        break;
    case 2:
        RandomBlockSet(nativeInitListH, param);
        RandomBlockSet(nativeInitListI, param);
        break;
    }
    if (Random() & 1) {
        RandomBlockSet(nativeInitListF, param);
    } else {
        RandomBlockSet(nativeInitListG, param);
    }
}
