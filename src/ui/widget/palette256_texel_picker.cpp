#include "ui/widget/texel_picker.h"

// Palette256TexelPicker constructor (0x020b75f0): size, palette, texels and row stride of a 256 colour texture. The
// texels follow the palette.

namespace ntmv {
namespace m2d {
namespace detail {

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
