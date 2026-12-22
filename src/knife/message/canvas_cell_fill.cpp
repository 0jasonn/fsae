#include "knife/message/canvas_cells.h"
#include "sdk/mi/mi_memory.h"

// CanvasCell_FillRect (0x020c5284, provisional name): fills the rectangle (startX, startY, countX, countY) of one 8x8 character cell with the fill word. A whole cell is
// cleared directly; otherwise the pixel columns are selected with a mask (one word a row at 4 bits a pixel, two words
// a row at 8 bits a pixel).
void CanvasCell_FillRect(u8 *dst, s32 startX, s32 startY, s32 countX, s32 countY, u32 fill, s32 canvasDepth) {
    if (countX == 8 && countY == 8) {
        MIi_CpuClearFast(fill, dst, canvasDepth << 3);
    } else if (canvasDepth == 4) {
        u32 start;
        u32 mask;
        u32 *line;
        u32 shift;
        u32 data;
        u32 *lineEnd;

        start = startX * 4;
        shift = 32 - (start + countX * 4);
        mask = 0xffffffff;
        mask >>= start;
        mask <<= shift + startX * 4;
        line = (u32 *)dst + startY;
        lineEnd = line + countY;
        data = fill & (mask >> shift);
        mask = ~(mask >> shift);
        for (; line < lineEnd; line++) {
            *line = (*line & mask) | data;
        }
    } else {
        u32 lowMask;
        u32 lowData;
        u32 bits;
        u32 highData;
        u32 highMask;
        u32 over;
        u32 *line;
        u32 *lineEnd;

        startX *= 8;
        countX = 64 - (startX + countX * 8);
        lowMask = 0xffffffff;
        lowMask >>= startX;
        if ((u32)countX >= 32) {
            over = countX - 32;
            lowMask = (lowMask << (startX + over)) >> over;
        } else {
            lowMask <<= startX;
        }
        bits = 0xffffffff << countX;
        if ((u32)startX >= 32) {
            over = startX - 32;
            highMask = (bits >> (over + countX)) << over;
        } else {
            highMask = bits >> countX;
        }
        line = (u32 *)dst + startY * 2;
        lineEnd = line + countY * 2;
        highData = fill & highMask;
        lowData = fill & lowMask;
        lowMask = ~lowMask;
        highMask = ~highMask;
        for (; line < lineEnd; line += 2) {
            line[0] = (line[0] & lowMask) | lowData;
            line[1] = (line[1] & highMask) | highData;
        }
    }
}
