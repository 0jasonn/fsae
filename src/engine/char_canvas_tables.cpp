#include "engine/record_init.h"
#include "knife/message/canvas_cells.h"

// The tables of the character canvas: the operations of each layout and the OBJ shapes.

const NNSG2dCharCanvasOps charCanvasVtblLine = {CharCanvas_DrawGlyphLine, CharCanvas_ClearLine,
                                                CharCanvas_ClearAreaLine};
const NNSG2dCharCanvasOps charCanvasVtbl1D = {CharCanvas_DrawGlyph1D, Plane_ClearFill, CharCanvas_ClearArea1D};
const NNSG2dCharCanvasOps charCanvasVtblContinuous = {CharCanvas_DrawGlyphLine, Plane_ClearFill,
                                                      CharCanvas_ClearAreaLine};

// log2 of the width and height in cells of the OBJ used for a block, by [log2 of the height][log2 of the width].
const RecordShapeTable recordShapeTable = {{
    {{0, 0}, {1, 0}, {2, 0}, {2, 0}},
    {{0, 1}, {1, 1}, {2, 1}, {2, 1}},
    {{0, 2}, {1, 2}, {2, 2}, {3, 2}},
    {{0, 2}, {1, 2}, {2, 3}, {3, 3}},
}};

// Shape and size bits of that OBJ (attribute 0 in the low halfword, attribute 1 in the high one), same indices.
const u32 obj_oamShapeTable[4][4] = {
    {0, 0x00004000, 0x40004000, 0},
    {0x00008000, 0x40000000, 0x80004000, 0},
    {0x40008000, 0x80008000, 0x80000000, 0xc0004000},
    {0, 0, 0xc0008000, 0xc0000000},
};
