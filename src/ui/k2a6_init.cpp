#include "engine/functions.h"
#include "ui/k2a6.h"
#include "game/scene.h"
#include "global.h"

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
        Scene_StoreTileIndices(data_02109484, 0x490, 0x485);
        break;
    case 1:
        Scene_StoreTileIndices(data_0210948c, 0x490, 0x485);
        break;
    case 2:
        Scene_StoreTileIndices(data_02109494, 0x490, 0x485);
        break;
    }
    switch (Random() % 3) {
    case 0:
        Scene_StoreTileIndices(data_0210949c, 0x485, 0x490);
        break;
    case 1:
        Scene_StoreTileIndices(data_021094a4, 0x485, 0x490);
        break;
    case 2:
        Scene_StoreTileIndices(data_021094ac, 0x485, 0x490);
        break;
    }
    switch (Random() % 3) {
    case 0:
        Scene_StoreTileIndices(data_021094b4, 0x477, 0x46e);
        break;
    case 1:
        Scene_StoreTileIndices(data_021094bc, 0x477, 0x46e);
        break;
    case 2:
        Scene_StoreTileIndices(data_021094c4, 0x477, 0x46e);
        break;
    }
    switch (Random() % 3) {
    case 0:
        Scene_StoreTileIndices(data_021094cc, 0x46e, 0x477);
        break;
    case 1:
        Scene_StoreTileIndices(data_021094d4, 0x46e, 0x477);
        break;
    case 2:
        Scene_StoreTileIndices(data_021094dc, 0x46e, 0x477);
        break;
    }
}
