#include "engine/functions.h"
#include "global.h"
#include "types.h"
#include "ui/widget/pane.h"
#include "ui/widget/tile_row_api.h"
#include "ui/widget/texel_picker.h"
#include "ui/widget/tilebuf.h"

// Recognize standard non-allocating placement construction in the caller's buffer.
#pragma use_simple_stdpnew on

inline void *operator new(size_t, void *storage) throw() {
    return storage;
}

// tile_row: function TileBuffer_getRow (0x020b7508), matching. The buffer is read with the fields +0x10 (base),
// +0x14 (row width) and +0x16 (row count, a power of two).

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

// tile_row_2: function TileMap_setupFromSrc (0x020b7528), matching. It follows TileBuffer_getRow.

// TileMap_setupFromSrc(self, src) (0x020b7528, provisional name): constructs the texel picker for the format of the
// texture src in the buffer self (format 4: 256 colour palette, format 7: direct colour). Returns self.
void *TileMap_setupFromSrc(void *self, void **src) {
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
