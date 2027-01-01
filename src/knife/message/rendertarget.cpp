#include "engine/functions.h"
#include "global.h"
#include "knife/message/rendertarget_api.h"
#include "knife/message/rendertarget.h"
#include "engine/record_init.h"
#include "engine/record_init_sized_api.h"
#include "knife/message/textrender_setup.h"
#include "sdk/gx/g2.h"
#include "knife/message/message_classes.h"

using namespace Knife::Message;

// RenderTarget (0x020a4ad8 to 0x020a4f44): a place a text renderer draws into: the constructor, the set
// up of a BG or OBJ target, finalize, the number of OBJs in use and the offset and priority of its pictograms.

RenderTarget::RenderTarget() {
    initialized = 0;
}

// initialize_forBG: sets up a BG text target (main screen layers 0 to 3, sub screen 10 to 13) on the character data of
// the layer, or on area when one is given
#pragma opt_common_subs off
s32 RenderTarget::initialize_forBG(void *area, bool main, int bgIndex, int charOffset, int cellX, int cellY,
                                   int widthCells, int heightCells, int extra, const PaletteSetting *palette) {
    u8 *base = NULL;
    BOOL color;

    finalize();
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

    finalize();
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

// RenderTarget::finalize() (0x020a4e8c): if the target is in use, clears its state block and the use flag
void RenderTarget::finalize(void) {
    if (initialized == 0) {
        return;
    }
    charBase = NULL;
    oamBase = NULL;
    mode = 0;
    charOffset = 0;
    cellX = 0;
    cellY = 0;
    widthCells = 0;
    heightCells = 0;
    objPriority = 0;
    firstOamIndex = 0;
    color256 = 0;
    extra = 0;
    pictogramOffsetX = 0;
    pictogramOffsetY = 0;
    pictogramPriority = 0;
    initialized = 0;
}

// RenderTarget::getNumberOfUsingOBJ() const (0x020a4ee0): the OBJ count of the target, for modes whose last digit is 4
// (anything else terminates the program)
s32 RenderTarget::getNumberOfUsingOBJ(void) const {
    if (mode % 10 == 4) {
        return CharCanvas_CalcObjCount(widthCells, heightCells);
    }
    OS_Terminate();
    return 0;
}

// Offset of the pictograms of a render target (0x020a4f30)
void RenderTarget::setPictogramOffset(s32 x, s32 y) {
    pictogramOffsetX = x;
    pictogramOffsetY = y;
}

// Priority of the pictograms of a render target (0x020a4f3c)
void RenderTarget::setPictogramPriority(s32 priority) {
    pictogramPriority = priority;
}
