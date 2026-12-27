#include "engine/functions.h"
#include "global.h"
#include "engine/clz.h"
#include "engine/record_init.h"
#include "knife/message/rendertarget.h"
#include "knife/message/text_box_api.h"
#include "sdk/gx/gx_oam.h"

// Covering a rectangle of 8x8 cells with OBJ, for the 1D and the 2D character mapping.

static inline void G2_SetOBJPosition(GXOamAttr *oam, s32 x, s32 y) {
    oam->attr01 = (oam->attr01 & ~0x01ff00ff) | (y & 0xff) | ((x & 0x1ff) << 16);
}

static inline void G2_SetOBJShape(GXOamAttr *oam, u32 shape) {
    oam->attr01 = (oam->attr01 & ~0xc000c000) | shape;
}

static inline void G2_SetOBJColorMode(GXOamAttr *oam, s32 color) {
    oam->attr01 = (oam->attr01 & ~0x2000) | (color << 13);
}

static inline void G2_SetOBJCharName(GXOamAttr *oam, s32 charName) {
    oam->attr2 = (u16)((oam->attr2 & ~0x3ff) | charName);
}

// Fills OAM entries with OBJ that cover areaWidth x areaHeight cells at pixel (x, y): a grid of the largest shape that
// fits, then the right, bottom and corner remainders by recursion. Character names run on (1D mapping, shift is the
// boundary shift). Returns the number of OBJ.
s32 NNS_G2dArrangeOBJ1D(GXOamAttr *cell, s32 areaWidth, s32 areaHeight, s32 x, s32 y, s32 color, s32 charName, s32 shift) {
    GXOamAttr *oam = cell;
    const s32 widthLog = areaWidth >= 8 ? 3 : 31 - CountLeadingZeros(areaWidth);
    const s32 heightLog = areaHeight >= 8 ? 3 : 31 - CountLeadingZeros(areaHeight);
    const RecordShapeEntry *entry = &recordShapeTable.entry[heightLog][widthLog];
    const s32 widthShift = entry->shape;
    const s32 heightShift = entry->size;
    const u32 coveredWidth = areaWidth & (0xffffffff << widthShift);
    const u32 coveredHeight = areaHeight & (0xffffffff << heightShift);
    const s32 charNameUnit = color == 0 ? 1 : 2;
    s32 used = 0;
    const u32 shape = CharCanvas_GetObjShape((u8 *)entry);
    s32 step;
    const s32 columns = areaWidth >> widthShift;
    const s32 rows = areaHeight >> heightShift;
    step = (charNameUnit << widthShift) << heightShift;
    s32 row;

    for (row = 0; row < rows; row++) {
        const s32 cellRow = row << heightShift;
        const s32 py = y + cellRow * 8;
        s32 column;

        for (column = 0; column < columns; column++) {
            const s32 cellColumn = column << widthShift;
            const s32 px = x + cellColumn * 8;

            G2_SetOBJPosition(oam, px, py);
            G2_SetOBJShape(oam, shape);
            G2_SetOBJCharName(oam, charName);
            G2_SetOBJColorMode(oam, color);
            oam++;
            charName += step >> shift;
        }
    }
    used += columns * rows;

    if (coveredWidth < areaWidth) {
        const u32 restWidth = areaWidth - coveredWidth;
        const s32 px = x + coveredWidth * 8;
        const s32 n = NNS_G2dArrangeOBJ1D(oam, restWidth, coveredHeight, px, y, color, charName, shift);
        oam += n;
        charName += (charNameUnit * restWidth * coveredHeight) >> shift;
        used += n;
    }
    if (coveredHeight < areaHeight) {
        const u32 restHeight = areaHeight - coveredHeight;
        const s32 n = NNS_G2dArrangeOBJ1D(oam, coveredWidth, restHeight, x, y + coveredHeight * 8, color, charName, shift);
        oam += n;
        charName += (charNameUnit * coveredWidth * restHeight) >> shift;
        used += n;
    }
    if (coveredWidth < areaWidth && coveredHeight < areaHeight) {
        const s32 n = NNS_G2dArrangeOBJ1D(oam, areaWidth - coveredWidth, areaHeight - coveredHeight, x + coveredWidth * 8,
                                    y + coveredHeight * 8, color, charName, shift);
        used += n;
    }
    return used;
}

// Like NNS_G2dArrangeOBJ1D for the 2D mapping: the character name of each OBJ follows its place on a character sheet 32
// wide. Returns the number of OBJ.
s32 NNS_G2dArrangeOBJ2DRect(void *cell, s32 areaWidth, s32 areaHeight, s32 x, s32 y, s32 color, s32 charName) {
    GXOamAttr *oam = (GXOamAttr *)cell;
    const s32 widthLog = areaWidth >= 8 ? 3 : 31 - CountLeadingZeros(areaWidth);
    const s32 heightLog = areaHeight >= 8 ? 3 : 31 - CountLeadingZeros(areaHeight);
    const RecordShapeEntry *entry = &recordShapeTable.entry[heightLog][widthLog];
    const s32 widthShift = entry->shape;
    const s32 heightShift = entry->size;
    const u32 coveredWidth = areaWidth & (0xffffffff << widthShift);
    const u32 coveredHeight = areaHeight & (0xffffffff << heightShift);
    s32 charNameUnit = 1;
    if (color) {
        charNameUnit = 2;
    }
    s32 used = 0;
    const u32 shape = CharCanvas_GetObjShape((u8 *)entry);
    const s32 columns = areaWidth >> widthShift;
    const s32 rows = areaHeight >> heightShift;

    s32 row;
    for (row = 0; row < rows; row++) {
        const s32 cellRow = row << heightShift;
        const s32 py = y + cellRow * 8;
        s32 column;

        for (column = 0; column < columns; column++) {
            const s32 cellColumn = column << widthShift;
            const s32 px = x + cellColumn * 8;
            const s32 name = charName + (row << heightShift) * 32 + cellColumn * charNameUnit;

            G2_SetOBJPosition(oam, px, py);
            G2_SetOBJShape(oam, shape);
            G2_SetOBJCharName(oam, name);
            G2_SetOBJColorMode(oam, color);
            oam++;
        }
    }
    used += columns * rows;

    if (coveredWidth < areaWidth) {
        const s32 n = NNS_G2dArrangeOBJ2DRect(oam, areaWidth - coveredWidth, coveredHeight, x + coveredWidth * 8, y, color,
                                    charName + coveredWidth * charNameUnit);
        oam += n;
        used += n;
    }
    if (coveredHeight < areaHeight) {
        const u32 restHeight = areaHeight - coveredHeight;
        const s32 n = NNS_G2dArrangeOBJ2DRect(oam, coveredWidth, restHeight, x, y + coveredHeight * 8, color,
                                    charName + coveredHeight * 32);
        oam += n;
        used += n;
    }
    if (coveredWidth < areaWidth && coveredHeight < areaHeight) {
        const s32 n = NNS_G2dArrangeOBJ2DRect(oam, areaWidth - coveredWidth, areaHeight - coveredHeight, x + coveredWidth * 8,
                                    y + coveredHeight * 8, color,
                                    charName + coveredHeight * 32 + coveredWidth * charNameUnit);
        used += n;
    }
    return used;
}
