#include "knife/message/canvas_cells.h"
#include "engine/record_init.h"
#include "engine/clz.h"

static inline u32 LowBits(u32 value, u32 bits) { return value & ~(~0 << bits); }

static inline s32 ClampLog2(s32 cells) {
    return cells >= 8 ? 3 : 31 - CountLeadingZeros(cells);
}

// The canvas is split into an area of whole blocks and, to its right and below it, strips too narrow for the
// block shape. Each strip is handled by another pass with the block shape that fits it.
u32 CharCanvas_GetCharIndex1D(u32 cellX, u32 cellY, u32 widthCells, u32 heightCells, u32 shiftX, u32 shiftY) {
    u32 fullHeight;
    u32 fullWidth;
    u32 offset = 0;

    for (;;) {
        fullHeight = heightCells & (~0 << shiftY);
        fullWidth = widthCells & (~0 << shiftX);
        if (fullHeight <= cellY) {
            offset += widthCells * fullHeight;
            if (fullWidth > cellX) {
                widthCells = fullWidth;
                cellY -= fullHeight;
                heightCells -= fullHeight;
            } else {
                heightCells -= fullHeight;
                offset += fullWidth * heightCells;
                cellX -= fullWidth;
                cellY -= fullHeight;
                widthCells -= fullWidth;
            }
        } else {
            u32 lowY = ~(~0 << shiftY);
            if (fullWidth <= cellX) {
                offset += fullWidth * fullHeight;
                heightCells = fullHeight;
                cellX -= fullWidth;
                widthCells -= fullWidth;
            } else {
                offset += fullWidth * (cellY & (~0 << shiftY));
                return offset + ((cellX & (~0 << shiftX)) << shiftY) + ((cellY & lowY) << shiftX) +
                       LowBits(cellX, shiftX);
            }
        }
        {
            s32 widthLog = ClampLog2(widthCells);
            s32 heightLog = ClampLog2(heightCells);
            const RecordShapeEntry *entry = &recordShapeTable.entry[heightLog][widthLog];

            shiftX = entry->shape;
            shiftY = entry->size;
        }
    }
}
