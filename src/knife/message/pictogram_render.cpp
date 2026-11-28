#include "knife/message/pictogram.h"

// The NitroSDK G2_SetOBJAttr interface packs attributes 0/1 and 2 together.
// This inline reconstruction is used here with normal mode, no effects, and no affine parameter.
enum GXOamMode { GX_OAM_MODE_NORMAL };
enum GXOamColorMode { GX_OAM_COLORMODE_16, GX_OAM_COLORMODE_256 };

static inline void G2_SetOBJAttr(GXOamAttr *oam, int x, int y, int priority, GXOamMode mode, BOOL mosaic,
                                GXOamEffect effect, GXOamShape shape, GXOamColorMode color, int charName,
                                int colorParam, int rsParam) {
    *(u32 *)oam = (((y & 0xff) | ((u32)color << 13)) | (u32)shape) | ((u32)(x & 0x1ff) << 16) |
                  ((u32)mode << 10) | ((u32)mosaic << 12) | (u32)effect | ((u32)rsParam << 25);
    oam->attr2 = (u32)charName | ((u32)priority << 10) | ((u32)colorParam << 12);
}

namespace Knife {
namespace Message {

s32 PictogramRenderer::renderPictogram(PictogramID id, int x, int y, int priority) {
    if (!oam) {
        return -1;
    }
    int index = findEmptyIndex();
    if (index < 0) {
        return -1;
    }
    GXOamColorMode color = GX_OAM_COLORMODE_16;
    if (charInfo.entries[id].colorMode) {
        color = GX_OAM_COLORMODE_256;
    }
    G2_SetOBJAttr(&oam[index], x, y, priority, GX_OAM_MODE_NORMAL, 0, (GXOamEffect)0, (GXOamShape)0x40000000,
                  color, charInfo.entries[id].charNo, charInfo.entries[id].palette, 0);
    usedBits[index / 32] |= 1u << (index % 32);
    return index;
}

}
}
