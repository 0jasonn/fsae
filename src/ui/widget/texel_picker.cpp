#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "ui/widget/tile_row_api.h"
#include "ui/widget/texel_picker.h"
#include "ui/widget/tilebuf.h"
#include "ui/widget/tile_map.h"
#include "ui/widget/tile_attr_api.h"
#include "ui/widget/tile_record.h"

// The texel pickers of the layout library (ui/widget/texel_picker.h): the factory that picks the class for a texture
// format, their constructors and pick functions, and the row lookup of a tile buffer. TileMap is the plain struct
// form of the picker classes (base at +4, cell flags table at +8, row stride at +0x10, a flag byte at +0x14).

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
void *TexelPicker_create(void *self, void **src) {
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
    return self;
}

// TexelPicker_pick(self) (0x020b7570, provisional name): returns 0
s32 TexelPicker_pick(void *self) {
    return 0;
}

// DirectTexelPicker constructor (0x020b7578): size, texels and row stride of a direct colour texture.

namespace ntmv {
namespace m2d {
namespace detail {

// Takes size, texels and row stride from a direct colour texture.
DirectTexelPicker::DirectTexelPicker(const TextureHandle &texture) {
    const TextureResource *resource = texture.resource;

    setSize(resource->file->width, resource->file->height);
    texels = texture.resource->file->cells;
    stride = width * 2;
}

} // namespace detail
} // namespace m2d
} // namespace ntmv

// DirectTexelPicker_pick(self, pos) (0x020b75d0, provisional name): the halfword at column pos[0] of row pos[1]
extern "C" u16 DirectTexelPicker_pick(TileMap *self, const s16 *pos);
u16 DirectTexelPicker_pick(TileMap *self, const s16 *pos) {
    return *(u16 *)(self->base + pos[1] * self->stride + pos[0] * 2);
}

// Palette256TexelPicker constructor (0x020b75f0): size, palette, texels and row stride of a 256 colour texture. The
// texels follow the palette.

namespace ntmv {
namespace m2d {
namespace detail {

// Takes size, palette, texels (after the palette) and row stride from a 256 colour texture.
Palette256TexelPicker::Palette256TexelPicker(const TextureHandle &texture) {
    const TextureResource *resource = texture.resource;

    setSize(resource->file->width, resource->file->height);
    const TileRecord *file = texture.resource->file;
    palette = (const u16 *)file->cells;
    texels = (const u8 *)(palette + file->offset);
    stride = width;
    color0Transparent = file->flag != 0;
}

} // namespace detail
} // namespace m2d
} // namespace ntmv

// Palette256TexelPicker_pick(self, pos) (0x020b766c, provisional name): the cell at pos (one byte) indexes the flags table; the
// result has bit 0x8000 set unless the cell is 0 and the flag byte is set (then it is cleared)
u16 Palette256TexelPicker_pick(void *selfv, const s16 *pos) {
    TileMap *self = (TileMap *)selfv;
    u8 *row;
    u32 cell;
    u32 bits;
    u16 *table;

    row = self->base + pos[1] * self->stride;
    cell = row[pos[0]];
    bits = 0x8000;
    if (cell == 0) {
        if (self->color0Transparent != 0) {
            bits = 0;
        }
    }
    table = (u16 *)self->palette;
    return (u16)(bits | table[cell]);
}
