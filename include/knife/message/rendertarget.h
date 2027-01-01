#ifndef KNIFE_MESSAGE_RENDERTARGET_H
#define KNIFE_MESSAGE_RENDERTARGET_H

#include "engine/functions.h"
#include "knife/message/knife_canvas.h"
#include "knife/subtask/subtask.h"

extern "C" s32 NNS_G2dArrangeOBJ1D(GXOamAttr *cell, s32 width, s32 height, s32 x, s32 y,
                             s32 color256, s32 charNo, s32 shift);

namespace Knife {
namespace Message {

// Palette setting of a render target (two bytes; the scene info keeps four of them per screen and layer)
struct PaletteSetting {
    u8 pairs[4][2];
};

// Knife::Message::RenderTarget (0x68 bytes): a rectangle of BG or OBJ text. The character canvas of the target is
// embedded at 0x04.
class RenderTarget {
public:
    RenderTarget();
    virtual ~RenderTarget(); // inline in textrender_scene.cpp
    s32 initialize_forBG(void *area, bool main, int bgIndex, int charOffset, int cellX, int cellY, int widthCells, int heightCells,
                         int extra, const PaletteSetting *palette);                                 // 0x020a4af0
    s32 initialize_forOBJ(void *area, GXOamAttr *oam, bool main, int charOffset, int cellX, int cellY, int widthCells,
                          int heightCells, int attrA, int attrB, bool color256, int extra,
                          const PaletteSetting *palette);                                           // 0x020a4cc4
    void finalize(void);                                                                            // 0x020a4e8c
    s32 getNumberOfUsingOBJ(void) const;                                                            // 0x020a4ee0
    void setPictogramOffset(s32 x, s32 y);                                                          // 0x020a4f30
    void setPictogramPriority(s32 priority);                                                        // 0x020a4f3c

    NNSG2dCharCanvas canvas;      // 0x04
    u8 initialized;               // 0x1c: set by initialize, cleared by finalize
    u8 unk_1d[3];
    u8 *charBase;                 // 0x20: character data of the target
    GXOamAttr *oamBase;           // 0x24: OAM entries (OBJ targets); NULL for BG
    s32 mode;                     // 0x28: 0-3 main BG, 4 main OBJ, 10-13 sub BG, 14 sub OBJ; 5 and 0x0f draw nothing
    s32 charOffset;               // 0x2c: first character (in tiles when no area is given)
    s32 cellX;                    // 0x30: passed to the screen queries
    s32 cellY;                    // 0x34
    s32 widthCells;                   // 0x38: width in cells (first argument of the OBJ count query)
    s32 heightCells;                   // 0x3c: height in cells (second argument of the OBJ count query)
    s32 objPriority;                   // 0x40: OBJ attribute (0 for BG)
    s32 firstOamIndex;                   // 0x44: OBJ attribute (0 for BG)
    u8 color256;                  // 0x48: 8 bit characters
    u8 unk_49[3];
    s32 extra;                    // 0x4c
    s32 pictogramOffsetX;                   // 0x50: pictogram x offset (OBJ targets)
    s32 pictogramOffsetY;                   // 0x54: pictogram y offset
    s32 pictogramPriority;                   // 0x58: pictogram attribute
    s16 textStartX;                   // 0x5c: text start x
    s16 textStartY;                   // 0x5e: text start y
    PaletteSetting palette;    // 0x60
};

}
}

#endif
