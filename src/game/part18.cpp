#include "engine/functions.h"
#include "game/part_native_init.h"
#include "game/scene.h"
#include "global.h"

// Room part 0x18, for 3 players: its random blocks.

// Places the blocks of one of two position lists, picked at random.
void part18_native_init(u8 param) {
    if ((Random() & 1) != 0) {
        RandomBlockSet(part18_blocks_set, param);
    } else {
        RandomBlockSet(part18_blocks_clear, param);
    }
}
