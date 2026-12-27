#include "engine/functions.h"
#include "game/scene.h"
#include "global.h"

// Random stage set-up: places the blocks of one of three position lists, picked at random (RandomBlockSet).
void knife_native_init_053428(u8 param) {
    u8 roll = Random();
    if (roll < 0x55) {
        RandomBlockSet(spawnList_053428_set, param);
    } else if (roll < 0xaa) {
        RandomBlockSet(spawnList_053428_mid, param);
    } else {
        RandomBlockSet(spawnList_053428_high, param);
    }
}

// Places the blocks of one of three position lists, picked at random.
void knife_native_init_053484(u8 param) {
    u8 roll = Random();
    if (roll < 0x55) {
        RandomBlockSet(spawnList_053484_set, param);
    } else if (roll < 0xaa) {
        RandomBlockSet(spawnList_053484_mid, param);
    } else {
        RandomBlockSet(spawnList_053484_high, param);
    }
}

// Places the blocks of one of three position lists, picked at random.
void knife_native_init_0534e0(u8 param) {
    u8 roll = Random();
    if (roll < 0x55) {
        RandomBlockSet(spawnList_0534e0_set, param);
    } else if (roll < 0xaa) {
        RandomBlockSet(spawnList_0534e0_mid, param);
    } else {
        RandomBlockSet(spawnList_0534e0_high, param);
    }
}

// Volcano (kazan) set-up 2A1: places the blocks of one of two position lists, picked at random.
void Init_Kazan2A1(void) {
    if ((Random() & 1) != 0) {
        RandomBlockSet(spawnList_kazan2a1_set, 1);
    } else {
        RandomBlockSet(spawnList_kazan2a1_clear, 1);
    }
}

// Converts the two points in pos (x0, y0, x1, y1) to tile indices, offset by areaOrigins, and writes them
// to the two layers with func_02083694.
void Scene_StoreTileIndices(const u16 *pos, u32 layer0, u32 layer1) {
    func_02083694(layer0, (u16)(((pos[0] + areaOrigins[2]) >> 4) | (((pos[1] + areaOrigins[3]) >> 4) << 6)), 0x4000);
    func_02083694(layer1, (u16)(((pos[2] + areaOrigins[2]) >> 4) | (((pos[3] + areaOrigins[3]) >> 4) << 6)), 0x4000);
}
