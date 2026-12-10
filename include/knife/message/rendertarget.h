#ifndef KNIFE_MESSAGE_RENDERTARGET_H
#define KNIFE_MESSAGE_RENDERTARGET_H

#include "engine/functions.h"
#include "knife/message/knife_canvas.h"
#include "knife/subtask/subtask.h"

extern "C" s32 func_020c6250(GXOamAttr *cell, s32 width, s32 height, s32 x, s32 y,
                             s32 color256, s32 charNo, s32 shift);

namespace Knife {
namespace Message {

// Palette setting of a render target (two bytes; the scene info keeps four of them per screen and layer)
struct PaletteSetting {
    u8 value0;
    u8 value1;
};

// Knife::Message::RenderTarget (0x68 bytes): a rectangle of BG or OBJ text. The vtable pointer is at 0x00 and the
// character canvas of the target is embedded at 0x04.
class RenderTarget {
public:
    s32 initialize_forBG(void *area, bool main, int bgIndex, int charOffset, int cellX, int cellY, int widthCells, int heightCells,
                         int extra, const PaletteSetting *palette);                                 // 0x020a4af0
    s32 initialize_forOBJ(void *area, GXOamAttr *oam, bool main, int charOffset, int cellX, int cellY, int widthCells,
                          int heightCells, int attrA, int attrB, bool color256, int extra,
                          const PaletteSetting *palette);                                           // 0x020a4cc4
    s32 getNumberOfUsingOBJ(void) const;                                                            // 0x020a4ee0

    void *vtbl;                   // 0x00
    NNSG2dCharCanvas canvas;      // 0x04
    u8 initialized;               // 0x1c: set by initialize, cleared by finalize
    u8 unk_1d[3];
    u8 *charBase;                 // 0x20: character data of the target
    GXOamAttr *oamBase;           // 0x24: OAM entries (OBJ targets); NULL for BG
    s32 mode;                     // 0x28: 0-3 main BG, 4 main OBJ, 10-13 sub BG, 14 sub OBJ; 5 and 0x0f draw nothing
    s32 charOffset;               // 0x2c: first character (in tiles when no area is given)
    s32 cellX;                    // 0x30: passed to the screen queries
    s32 cellY;                    // 0x34
    s32 unk_38;                   // 0x38: width in cells (first argument of the OBJ count query)
    s32 unk_3c;                   // 0x3c: height in cells (second argument of the OBJ count query)
    s32 unk_40;                   // 0x40: OBJ attribute (0 for BG)
    s32 unk_44;                   // 0x44: OBJ attribute (0 for BG)
    u8 color256;                  // 0x48: 8 bit characters
    u8 unk_49[3];
    s32 extra;                    // 0x4c
    s32 unk_50;                   // 0x50: pictogram x offset (OBJ targets)
    s32 unk_54;                   // 0x54: pictogram y offset
    s32 unk_58;                   // 0x58: pictogram attribute
    s16 unk_5c;                   // 0x5c: text start x
    s16 unk_5e;                   // 0x5e: text start y
    PaletteSetting palette[4];    // 0x60
};

}
}

#endif
