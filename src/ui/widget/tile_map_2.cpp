#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "ui/widget/tile_map.h"

// tile_map: functions TexelPicker_pick (0x020b7570), the constructor of DirectTexelPicker (0x020b7578) and DirectTexelPicker_pick (0x020b75d0).
// TileMap is the plain struct form of the picker classes (ui/widget/texel_picker.h).


// DirectTexelPicker_pick(self, pos) (0x020b75d0, provisional name): the halfword at column pos[0] of row pos[1]
extern "C" u16 DirectTexelPicker_pick(TileMap *self, const s16 *pos);
u16 DirectTexelPicker_pick(TileMap *self, const s16 *pos) {
    return *(u16 *)(self->base + pos[1] * self->stride + pos[0] * 2);
}
