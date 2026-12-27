#include "engine/functions.h"
#include "global.h"
#include "knife/message/pictogram_ctor_api.h"
#include "knife/message/rendertarget_api.h"
#include "knife/message/rendertarget.h"
#include "engine/record_init.h"
#include "engine/record_init_sized_api.h"
#include "knife/message/textrender_setup.h"
#include "sdk/gx/g2.h"
#include "knife/message/message_classes.h"
#include "knife/message/textrender_setters_api.h"

// Knife::Message::RenderTarget (0x020a4ad8 to 0x020a4f44): a place a text renderer draws into: the constructor, the set
// up of a BG or OBJ target, finalize, the number of OBJs in use and the offset and priority of its pictograms.

// RenderTarget::RenderTarget() (0x020a4ad8): sets the vtable and marks the target as not in use
void *Knife_Message_RenderTarget_RenderTarget(void *selfv) {
    Knife::Message::RenderTarget *self = (Knife::Message::RenderTarget *)selfv;
    self->vtbl = Knife_Message_RenderTarget_vtable;
    self->initialized = 0;
    return self;
}

namespace Knife {
namespace Message {

// initialize_forBG: sets up a BG text target (main screen layers 0 to 3, sub screen 10 to 13) on the character data of
// the layer, or on area when one is given
#pragma opt_common_subs off
s32 RenderTarget::initialize_forBG(void *area, bool main, int bgIndex, int charOffset, int cellX, int cellY,
                                   int widthCells, int heightCells, int extra, const PaletteSetting *palette) {
    u8 *base = NULL;
    BOOL color;

    Knife_Message_RenderTarget_finalize(this);
    this->mode = bgIndex;
    if (!main)
        this->mode = bgIndex + 10;
    switch (this->mode) {
    case 0:
        base = (u8 *)G2_GetBG0CharPtr();
        color = (*(volatile u16 *)0x04000008 & 0x80) ? TRUE : FALSE;
        break;
    case 1:
        base = (u8 *)G2_GetBG1CharPtr();
        color = (*(volatile u16 *)0x0400000a & 0x80) ? TRUE : FALSE;
        break;
    case 2:
        base = (u8 *)G2_GetBG2CharPtr();
        color = (*(volatile u16 *)0x0400000c & 0x80) ? TRUE : FALSE;
        break;
    case 3:
        base = (u8 *)G2_GetBG3CharPtr();
        color = (*(volatile u16 *)0x0400000e & 0x80) ? TRUE : FALSE;
        break;
    case 10:
        base = (u8 *)G2S_GetBG0CharPtr();
        color = (*(volatile u16 *)0x04001008 & 0x80) ? TRUE : FALSE;
        break;
    case 11:
        base = (u8 *)G2S_GetBG1CharPtr();
        color = (*(volatile u16 *)0x0400100a & 0x80) ? TRUE : FALSE;
        break;
    case 12:
        base = (u8 *)G2S_GetBG2CharPtr();
        color = (*(volatile u16 *)0x0400100c & 0x80) ? TRUE : FALSE;
        break;
    case 13:
        base = (u8 *)G2S_GetBG3CharPtr();
        color = (*(volatile u16 *)0x0400100e & 0x80) ? TRUE : FALSE;
        break;
    }
    base += charOffset * (color ? 0x40 : 0x20);
    if (area != NULL)
        base = (u8 *)area;
    NNS_G2dCharCanvasInitForBG(&this->canvas, base, widthCells, heightCells, color ? 8 : 4);

    this->charBase = base;
    this->oamBase = NULL;
    this->charOffset = charOffset;
    this->cellX = cellX;
    this->cellY = cellY;
    this->widthCells = widthCells;
    this->heightCells = heightCells;
    this->objPriority = 0;
    this->firstOamIndex = 0;
    this->color256 = 0;
    this->extra = extra;
    this->palette = *palette;
    this->pictogramOffsetX = 0;
    this->pictogramOffsetY = 0;
    this->pictogramPriority = 0;
    this->initialized = 1;
    return 1;
}

// initialize_forOBJ: sets up an OBJ text target; the character step follows the OBJ VRAM mode of the screen
s32 RenderTarget::initialize_forOBJ(void *area, GXOamAttr *oam, bool main, int charOffset, int cellX, int cellY,
                                    int widthCells, int heightCells, int attrA, int attrB, bool color256, int extra,
                                    const PaletteSetting *palette) {
    u8 *vram;
    s32 vramMode;
    u32 bytes;
    u8 *base;

    Knife_Message_RenderTarget_finalize(this);
    this->mode = main ? 4 : 0xe;
    if (main) {
        vramMode = *(volatile u32 *)0x04000000;
        vramMode &= 0x300010;
        vram = (u8 *)0x06400000;
    } else {
        vramMode = *(volatile u32 *)0x04001000;
        vramMode &= 0x300010;
        vram = (u8 *)0x06600000;
    }
    switch (vramMode) {
    case 0:
        bytes = 0x20;
        break;
    case 0x10:
        bytes = 0x20;
        break;
    case 0x100010:
        bytes = 0x40;
        break;
    case 0x200010:
        bytes = 0x80;
        break;
    case 0x300010:
        bytes = 0x100;
        break;
    }
    if (color256)
        bytes <<= 1;
    base = vram + charOffset * bytes;
    if (area != NULL)
        base = (u8 *)area;
    if (vramMode != 0) {
        NNS_G2dCharCanvasInitForOBJ1D((u8 *)&this->canvas, (u32)base, widthCells, heightCells, color256 ? 8 : 4);
    } else {
        NNS_G2dCharCanvasInitForOBJ2DRect((u8 *)&this->canvas, (u32)base, widthCells, heightCells, color256 ? 8 : 4);
    }
    if (oam == NULL)
        oam = main ? (GXOamAttr *)0x07000000 : (GXOamAttr *)0x07000400;

    this->charBase = base;
    this->oamBase = oam;
    this->charOffset = charOffset;
    this->cellX = cellX;
    this->cellY = cellY;
    this->widthCells = widthCells;
    this->heightCells = heightCells;
    this->objPriority = attrA;
    this->firstOamIndex = attrB;
    this->color256 = color256;
    this->extra = extra;
    this->palette = *palette;
    this->pictogramOffsetX = cellX;
    this->pictogramOffsetY = cellY;
    this->pictogramPriority = attrA;
    this->initialized = 1;
    return 1;
}

}
}

// RenderTarget::finalize() (0x020a4e8c): if the target is in use, clears its state block and the use flag
void Knife_Message_RenderTarget_finalize(void *self) {
    Knife::Message::RenderTarget *target = (Knife::Message::RenderTarget *)self;

    if (target->initialized == 0) {
        return;
    }
    target->charBase = NULL;
    target->oamBase = NULL;
    target->mode = 0;
    target->charOffset = 0;
    target->cellX = 0;
    target->cellY = 0;
    target->widthCells = 0;
    target->heightCells = 0;
    target->objPriority = 0;
    target->firstOamIndex = 0;
    target->color256 = 0;
    target->extra = 0;
    target->pictogramOffsetX = 0;
    target->pictogramOffsetY = 0;
    target->pictogramPriority = 0;
    target->initialized = 0;
}

namespace Knife {
namespace Message {

// RenderTarget::getNumberOfUsingOBJ() const (0x020a4ee0): the OBJ count of the target, for modes whose last digit is 4
// (anything else terminates the program)
s32 RenderTarget::getNumberOfUsingOBJ(void) const {
    if (mode % 10 == 4) {
        return CharCanvas_CalcObjCount(widthCells, heightCells);
    }
    OS_Terminate();
    return 0;
}

}
}

// Offset of the pictograms of a render target (0x020a4f30)
void Knife_Message_RenderTarget_setPictogramOffset(Knife::Message::RenderTarget *self, s32 x, s32 y) {
    self->pictogramOffsetX = x;
    self->pictogramOffsetY = y;
}

// Priority of the pictograms of a render target (0x020a4f3c)
void Knife_Message_RenderTarget_setPictogramPriority(Knife::Message::RenderTarget *self, s32 priority) {
    self->pictogramPriority = priority;
}
