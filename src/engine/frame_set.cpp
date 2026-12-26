#include "engine/functions.h"
#include "global.h"
#include "actor/object/pot.h"
#include "game/rankingsave.h"
#include "game/savemedia.h"
#include "engine/bg_buff.h"

// Scroll and map unit (module scr): FrameSet 0x0205715c, PartsSet 0x020571fc.
// Both load a map into the work buffer and copy it into the two BG layer buffers (BlockCopy).

#include "game/triangle.h"     // triangleTable: start of the map work buffer
extern u32 *data_020d7680[];     // map table indexed by frame
extern u32 *data_020d78b4[];     // parts map table
extern u16 data_020d8168[];      // (x, y) in pixels of each part

void FrameSet(u16 frame) {
    u16 *work = (u16 *)triangleTable;

    MemClearFast(work, 0x4000);
    MapLoad(data_020d7680[frame], 0);
    BlockCopy(bgBuffLayer1.screen, work, (u16)(mapState.limitX >> 4), (u16)((mapState.limitY >> 4) | 0x8000));
    BlockCopy(bgBuffLayer2.screen, work + 0x1000, (u16)(mapState.limitX >> 4), (u16)((mapState.limitY >> 4) | 0x8000));
    AtariMake();
}

void PartsSet(u16 part, u16 cellX, u16 cellY) {
    u16 *work = (u16 *)triangleTable;
    u32 *map;
    u16 x;
    u16 y;
    int offset;

    MemClearFast(work, 0x1000);
    map = data_020d78b4[part];
    x = data_020d8168[part * 2] >> 4;
    y = data_020d8168[part * 2 + 1] >> 4;
    MapLoad(map, 1);
    offset = cellX + cellY * 0x40;
    BlockCopy(bgBuffLayer1.screen + offset, work, x, (u16)(y | 0x8000));
    BlockCopy(bgBuffLayer2.screen + offset, work + 0x400, x, (u16)(y | 0x8000));
    AtariMake();
}

// Scroll and map unit 5 (module scr). Address -> name (original names):
//   0x020572b4 MultiRoomSet

extern "C" {
void MakeMapScreen(const void *src, void *dst);
}
extern u8 data_02140fa0[];
extern u8 data_02148fa0[];
#include "engine/palette_buff.h"
#include "engine/em2f_map_flag.h"

void MultiRoomSet(void) {
    MIi_CpuCopy32(bgBuffLayer1.screen, bgBuffLayer1.screenSave, 0x2000);
    MIi_CpuCopy32(bgBuffLayer2.screen, bgBuffLayer2.screenSave, 0x2000);
    MakeMapScreen(data_02140fa0, &bgBuffLayer1);
    MakeMapScreen(data_02148fa0, &bgBuffLayer2);
    MIi_CpuCopyFast(&mainPaletteBuffer[0x50], &mainPaletteBuffer[0x150], 0x20);
    em2f_mapFlag |= 0x200000;
}
