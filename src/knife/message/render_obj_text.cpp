#include "knife/message/message_classes.h"
namespace Knife {
namespace Message {

// TextRenderer::renderOBJText(RenderTarget const*) (0x020a5740): draws the text of an OBJ target into the cell buffer
// and sets the priority and palette bits of each OAM entry it wrote
s32 TextRenderer::renderOBJText(const RenderTarget *target) {
    const RenderTarget *t = target;
    s32 mode = t->mode;
    s32 bits;
    s32 flag;
    s32 sel;
    s32 count;
    s32 i;
    GXOamAttr *cell = (GXOamAttr *)t->oamBase;

    bits = (mode < 10) ? (*(volatile u32 *)0x04000000 & 0x300010) : (*(volatile u32 *)0x04001000 & 0x300010);
    flag = 0;
    if (t->color256) flag = 1;
    if (bits == 0) {
        count = NNS_G2dArrangeOBJ2DRect((u8 *)&cell[t->firstOamIndex], t->widthCells, t->heightCells, t->cellX, t->cellY, flag, t->charOffset);
    } else {
        switch (bits) {
        case 0x10:
            sel = 0;
            break;
        case 0x100010:
            sel = 1;
            break;
        case 0x200010:
            sel = 2;
            break;
        case 0x300010:
            sel = 3;
            break;
        default:
            sel = 0;
            break;
        }
        count = NNS_G2dArrangeOBJ1D(&cell[t->firstOamIndex], t->widthCells, t->heightCells, t->cellX, t->cellY, flag, t->charOffset, sel);
    }
    for (i = 0; i < count; i++) {
        GXOamAttr *entry = &cell[t->firstOamIndex + i];
        u32 attr = *(u32 *)&entry->attr2;
        attr = (attr & ~0xf000) | ((t->extra & 0xf) << 12);
        attr = (attr & ~0xc00) | ((t->objPriority & 3) << 10);
        *(u32 *)&entry->attr2 = attr;
    }
    return 1;
}

}
}
