#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "game/rankingsave.h"
#include "game/savemedia.h"
#include "engine/bg_buff.h"
#include "engine/bg_map_screen.h"
#include "engine/map_lists.h"   // frameMapTable, partMapTable

#include "game/triangle.h"     // triangleTable: start of the map work buffer

// Map loading (module scr): frame maps, parts and the screens of rooms.

extern u16 partSizeTable[];      // (x, y) in pixels of each part (part_size_table.cpp, const there)

// Loads the map of frame into the work buffer, copies it to both BG layers and rebuilds the collision (AtariMake).
void FrameSet(u16 frame) {
    u16 *work = (u16 *)triangleTable;

    MemClearFast(work, 0x4000);
    MapLoad((u32 *)frameMapTable[frame], 0);
    BlockCopy(bgBuffLayer1.screen, work, (u16)(mapState.limitX >> 4), (u16)((mapState.limitY >> 4) | 0x8000));
    BlockCopy(bgBuffLayer2.screen, work + 0x1000, (u16)(mapState.limitX >> 4), (u16)((mapState.limitY >> 4) | 0x8000));
    AtariMake();
}

// Loads the map of part into the work buffer, copies it into both layers at cell (cellX, cellY) and rebuilds the
// collision.
void PartsSet(u16 part, u16 cellX, u16 cellY) {
    u16 *work = (u16 *)triangleTable;
    const MapLoadEntry *map;
    u16 x;
    u16 y;
    int offset;

    MemClearFast(work, 0x1000);
    map = partMapTable[part];
    x = partSizeTable[part * 2] >> 4;
    y = partSizeTable[part * 2 + 1] >> 4;
    MapLoad((u32 *)map, 1);
    offset = cellX + cellY * 0x40;
    BlockCopy(bgBuffLayer1.screen + offset, work, x, (u16)(y | 0x8000));
    BlockCopy(bgBuffLayer2.screen + offset, work + 0x400, x, (u16)(y | 0x8000));
    AtariMake();
}

extern "C" {
void MakeMapScreen(const void *src, void *dst);
}
#include "engine/palette_buff.h"
#include "engine/pltt_upload_mask.h"

// Saves both layers' screens, builds new ones from data_02140fa0 and data_02148fa0, copies palette row 5 to row 0x15
// and marks it in plttUploadMainPendingMask (dirty rows).
void MultiRoomSet(void) {
    MIi_CpuCopy32(bgBuffLayer1.screen, bgBuffLayer1.screenSave, 0x2000);
    MIi_CpuCopy32(bgBuffLayer2.screen, bgBuffLayer2.screenSave, 0x2000);
    MakeMapScreen((u8 *)data_02140fa0, &bgBuffLayer1);
    MakeMapScreen((u8 *)data_02148fa0, &bgBuffLayer2);
    MIi_CpuCopyFast(&mainPaletteBuffer[0x50], &mainPaletteBuffer[0x150], 0x20);
    plttUploadMainPendingMask |= 0x200000;
}
