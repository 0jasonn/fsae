#ifndef UI_WIDGET_TEXEL_PICKER_H
#define UI_WIDGET_TEXEL_PICKER_H

// Texel pickers of the layout library: they read single texels of a texture as direct colours. The class names are the
// ones in the ROM's type information (N4ntmv3m2d6detail...: ntmv::m2d::detail). The base class has its vtable at 0x02126c18
// (TexelPicker_pick), DirectTexelPicker at 0x02126c3c (DirectTexelPicker_pick) and Palette256TexelPicker at 0x02126c30
// (Palette256TexelPicker_pick); TileMap in tile_record.h is the same object as a plain struct.

#include "global.h"
#include "types.h"
#include "ui/widget/tile_record.h"

typedef struct TextureResource {
    const TileRecord *file;
} TextureResource;

typedef struct TextureHandle {
    const TextureResource *resource;
} TextureHandle;

namespace ntmv {
namespace m2d {
namespace detail {

class TexelPicker {
public:
    TexelPicker()
        : texels(NULL), palette(NULL), width(0), height(0), stride(0), color0Transparent(false) {}
    virtual u16 pick(const s16 *pos) const;

protected:
    void setSize(u16 newWidth, u16 newHeight) {
        width = newWidth;
        height = newHeight;
    }

    const u8 *texels;       // 0x04
    const u16 *palette;     // 0x08
    s16 width;              // 0x0c
    s16 height;             // 0x0e
    s32 stride;             // 0x10: in bytes
    bool color0Transparent; // 0x14
};

class DirectTexelPicker : public TexelPicker {
public:
    DirectTexelPicker(const TextureHandle &texture);
    virtual u16 pick(const s16 *pos) const;
};

class Palette256TexelPicker : public TexelPicker {
public:
    Palette256TexelPicker(const TextureHandle &texture);
    virtual u16 pick(const s16 *pos) const;
};

} // namespace detail
} // namespace m2d
} // namespace ntmv

#endif
