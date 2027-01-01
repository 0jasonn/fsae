#include "engine/functions.h"
#include "ui/k2a6.h"
#include "game/scene.h"
#include "global.h"

// Tile pairs to change for the three layouts of each of the four map positions: x0, y0, x1, y1 inside the area.
static u16 k2a6_pointsD_1[] = {232, 440, 232, 392};
static u16 k2a6_pointsD_0[] = {136, 440, 136, 392};
static u16 k2a6_pointsC_2[] = {328, 8, 328, 56};
static u16 k2a6_pointsC_1[] = {232, 8, 232, 56};
static u16 k2a6_pointsC_0[] = {136, 8, 136, 56};
static u16 k2a6_pointsB_2[] = {440, 344, 392, 344};
static u16 k2a6_pointsB_1[] = {440, 232, 392, 232};
static u16 k2a6_pointsB_0[] = {440, 120, 392, 120};
static u16 k2a6_pointsA_2[] = {24, 344, 72, 344};
static u16 k2a6_pointsA_1[] = {24, 232, 72, 232};
static u16 k2a6_pointsA_0[] = {24, 120, 72, 120};
static u16 k2a6_pointsD_2[] = {328, 440, 328, 392};

// Converts the two points in pos (x0, y0, x1, y1) to tile indices, offset by areaOrigins, and writes them
// to the two layers with SetCellKind.
void Scene_StoreTileIndices(const u16 *pos, u32 layer0, u32 layer1) {
    SetCellKind(layer0, (u16)(((pos[0] + areaOrigins[2]) >> 4) | (((pos[1] + areaOrigins[3]) >> 4) << 6)), 0x4000);
    SetCellKind(layer1, (u16)(((pos[2] + areaOrigins[2]) >> 4) | (((pos[3] + areaOrigins[3]) >> 4) << 6)), 0x4000);
}

// k2a6_init(unsigned char) (0x020535fc): for each of four map positions picks one of three tile layouts at random and stores
// its tile indices into the two layers of the scene.
void k2a6_init(u8 unused) {
    switch (Random() % 3) {
    case 0:
        Scene_StoreTileIndices(k2a6_pointsA_0, 0x490, 0x485);
        break;
    case 1:
        Scene_StoreTileIndices(k2a6_pointsA_1, 0x490, 0x485);
        break;
    case 2:
        Scene_StoreTileIndices(k2a6_pointsA_2, 0x490, 0x485);
        break;
    }
    switch (Random() % 3) {
    case 0:
        Scene_StoreTileIndices(k2a6_pointsB_0, 0x485, 0x490);
        break;
    case 1:
        Scene_StoreTileIndices(k2a6_pointsB_1, 0x485, 0x490);
        break;
    case 2:
        Scene_StoreTileIndices(k2a6_pointsB_2, 0x485, 0x490);
        break;
    }
    switch (Random() % 3) {
    case 0:
        Scene_StoreTileIndices(k2a6_pointsC_0, 0x477, 0x46e);
        break;
    case 1:
        Scene_StoreTileIndices(k2a6_pointsC_1, 0x477, 0x46e);
        break;
    case 2:
        Scene_StoreTileIndices(k2a6_pointsC_2, 0x477, 0x46e);
        break;
    }
    switch (Random() % 3) {
    case 0:
        Scene_StoreTileIndices(k2a6_pointsD_0, 0x46e, 0x477);
        break;
    case 1:
        Scene_StoreTileIndices(k2a6_pointsD_1, 0x46e, 0x477);
        break;
    case 2:
        Scene_StoreTileIndices(k2a6_pointsD_2, 0x46e, 0x477);
        break;
    }
}
