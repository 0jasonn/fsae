#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "ui/widget/tile_map.h"

// tile_map: functions TexelPicker_pick (0x020b7570), the constructor of DirectTexelPicker (0x020b7578) and DirectTexelPicker_pick (0x020b75d0).
// TileMap is the plain struct form of the picker classes (ui/widget/texel_picker.h).


// TexelPicker_pick(self) (0x020b7570, provisional name): returns 0
s32 TexelPicker_pick(void *self) {
    return 0;
}
