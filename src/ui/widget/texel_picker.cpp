#include "engine/functions.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "ui/widget/pane_calc.h"
#include "ui/widget/texel_picker.h"
#include "ui/widget/tile_record.h"
#include "ui/widget/tile_row_api.h"
#include "ui/widget/tilebuf.h"

// The texel pickers of the layout library (ui/widget/texel_picker.h): the factory that picks the class for a texture
// format, their constructors and pick functions; also the row lookup of a tile buffer and the scale records
// of the panes.

// Recognize standard non-allocating placement construction in the caller's buffer.
#pragma use_simple_stdpnew on

// Placement new: constructs in the given storage.
inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

// TileBuffer_getRow(self, index) (0x020b7508, provisional name): pointer to the entry at index, the index wraps at
// the row count
u16 *TileBuffer_getRow(void *self, u32 index) {
    s16 rowCount;
    s16 rowWidth;
    u16 *base;

    base = ((TileBuffer *)self)->tiles;
    rowWidth = ((TileBuffer *)self)->width;
    rowCount = ((TileBuffer *)self)->height;
    return base + rowWidth * (index & (rowCount - 1));
}

// TexelPicker_create(self, src) (0x020b7528, provisional name): constructs the texel picker for the format of the
// texture src in the buffer self (format 4: 256 colour palette, format 7: direct colour). Returns self.
ntmv::m2d::detail::TexelPicker *TexelPicker_create(void *self, void **src) {
    const TextureHandle *texture = (const TextureHandle *)src;
    u8 format = texture->resource->file->kind;

    if (format != 4) {
        if (format == 7 && self != NULL) {
            ::new (self) ntmv::m2d::detail::DirectTexelPicker(*texture);
        }
    } else {
        if (self != NULL) {
            ::new (self) ntmv::m2d::detail::Palette256TexelPicker(*texture);
        }
    }
    return (ntmv::m2d::detail::TexelPicker *)self;
}

namespace ntmv {
namespace m2d {
namespace detail {

// The base class has no texels: 0, transparent (0x020b7570).
u16 TexelPicker::pick(Point pos) const {
    return 0;
}

// Takes size, texels and row stride from a direct colour texture (0x020b7578).
DirectTexelPicker::DirectTexelPicker(const TextureHandle &texture) {
    const TextureResource *resource = texture.resource;

    setSize(resource->file->width, resource->file->height);
    texels = texture.resource->file->cells;
    stride = width * 2;
}

// The halfword at column pos.x of row pos.y (0x020b75d0)
u16 DirectTexelPicker::pick(Point pos) const {
    return *(const u16 *)(texels + pos.y * stride + pos.x * 2);
}

// Takes size, palette, texels (after the palette) and row stride from a 256 colour texture (0x020b75f0).
Palette256TexelPicker::Palette256TexelPicker(const TextureHandle &texture) {
    const TextureResource *resource = texture.resource;

    setSize(resource->file->width, resource->file->height);
    const TileRecord *file = texture.resource->file;
    palette = (const u16 *)file->cells;
    texels = (const u8 *)(palette + file->offset);
    stride = width;
    color0Transparent = file->flag != 0;
}

// The palette colour of the texel at pos (0x020b766c). Bit 15 is set unless the texel is 0 and colour 0 is transparent.
u16 Palette256TexelPicker::pick(Point pos) const {
    const u8 *row;
    u32 cell;
    u32 bits;
    const u16 *table;

    row = texels + pos.y * stride;
    cell = row[pos.x];
    bits = 0x8000;
    if (cell == 0) {
        if (color0Transparent != 0) {
            bits = 0;
        }
    }
    table = palette;
    return (u16)(bits | table[cell]);
}

} // namespace detail
} // namespace m2d
} // namespace ntmv

// The six ways to lay a picture out: as it is, and turned or mirrored for the sides and corners of a frame
static PaneScaleParam paneScaleParams[] = {
    {{0, 0}, {1, 1}, 0},  {{1, 0}, {-1, 1}, 0},  {{0, 1}, {1, -1}, 0},
    {{0, 1}, {1, -1}, 1}, {{1, 1}, {-1, -1}, 0}, {{1, 0}, {-1, 1}, 1},
};

// The scale record index (0x020b76bc)
PaneScaleParam *PaneScale_get(u32 index) {
    return &paneScaleParams[index];
}

// Base position in the picture (0x020b76d0): 0, or the last texel of an axis whose base in param is 1. The axis index of
// param is written first
void Pane_calcScaledBase(Point *base, const Point &picture, const PaneScaleParam *param) {
    u8 flag;
    int index;
    int other;

    flag = param->index;
    index = flag ? 1 : 0;
    other = index ^ 1;
    (*base)[index] = param->base[index] * (picture[index] - 1);
    (*base)[other] = param->base[other] * (picture[other] - 1);
}
