#include "engine/functions.h"
#include "game/fade_native.h"
#include "game/part_native_init.h"
#include "global.h"

// Frame 0x42 (stageNo 3, room 2): its random blocks.

// Sets up an area with random blocks: three of five lists (only eight of the ten choices can come up).
void frame42_native_init(u8 param) {
    switch (Random() & 7) {
    case 0:
        RandomBlockSet(data_020f9c7c, param);
        RandomBlockSet(data_020f9c85, param);
        RandomBlockSet(data_020f9c82, param);
        break;
    case 1:
        RandomBlockSet(data_020f9c7c, param);
        RandomBlockSet(data_020f9c85, param);
        RandomBlockSet(data_020f9c88, param);
        break;
    case 2:
        RandomBlockSet(data_020f9c7c, param);
        RandomBlockSet(data_020f9c85, param);
        RandomBlockSet(data_020f9c7f, param);
        break;
    case 3:
        RandomBlockSet(data_020f9c7c, param);
        RandomBlockSet(data_020f9c82, param);
        RandomBlockSet(data_020f9c88, param);
        break;
    case 4:
        RandomBlockSet(data_020f9c7c, param);
        RandomBlockSet(data_020f9c82, param);
        RandomBlockSet(data_020f9c7f, param);
        break;
    case 5:
        RandomBlockSet(data_020f9c7c, param);
        RandomBlockSet(data_020f9c88, param);
        RandomBlockSet(data_020f9c7f, param);
        break;
    case 6:
        RandomBlockSet(data_020f9c85, param);
        RandomBlockSet(data_020f9c82, param);
        RandomBlockSet(data_020f9c7f, param);
        break;
    case 7:
        RandomBlockSet(data_020f9c85, param);
        RandomBlockSet(data_020f9c88, param);
        RandomBlockSet(data_020f9c7f, param);
        break;
    case 8:
        RandomBlockSet(data_020f9c82, param);
        RandomBlockSet(data_020f9c88, param);
        RandomBlockSet(data_020f9c7f, param);
        break;
    }
}
