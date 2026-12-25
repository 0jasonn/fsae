#include "knife/message/pictogram.h"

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
