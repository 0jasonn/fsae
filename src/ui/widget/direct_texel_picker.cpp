#include "ui/widget/texel_picker.h"

// DirectTexelPicker constructor (0x020b7578): size, texels and row stride of a direct colour texture.

namespace ntmv {
namespace m2d {
namespace detail {

DirectTexelPicker::DirectTexelPicker(const TextureHandle &texture) {
    const TextureResource *resource = texture.resource;

    setSize(resource->file->width, resource->file->height);
    texels = texture.resource->file->cells;
    stride = width * 2;
}

} // namespace detail
} // namespace m2d
} // namespace ntmv
