#include "engine/functions.h"
#include "game/part_native_init.h"
#include "game/scene.h"
#include "global.h"

// Room part 0x05, for 2 players: its random blocks.

// Places the blocks of one of two position lists, picked at random.
void part05_native_init(u8 param) {
    if ((Random() & 1) != 0) {
        RandomBlockSet(part05_blocks_set, param);
    } else {
        RandomBlockSet(part05_blocks_clear, param);
    }
}
