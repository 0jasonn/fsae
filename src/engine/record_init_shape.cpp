#include "engine/functions.h"
#include "engine/record_init.h"

static inline u32 CountLeadingZeros(u32 value) {
    asm { clz value, value }
    return value;
}

// NNS_G2dCharCanvasInitForOBJ1D (0x020c5f48): canvas on the characters of OBJs in 1D mapping. The cells lie in OBJ
// shaped blocks; their shape and size bits come from the width and height (at most 8 cells each).
void NNS_G2dCharCanvasInitForOBJ1D(u8 *self, u32 a, u32 width, u32 height, u32 d) {
    s32 widthLog;
    s32 heightLog;
    RecordShapeBits bits;

    if ((s32)width >= 8) {
        widthLog = 3;
    } else {
        widthLog = 31 - CountLeadingZeros(width);
    }
    if ((s32)height >= 8) {
        heightLog = 3;
    } else {
        heightLog = 31 - CountLeadingZeros(height);
    }
    const RecordShapeEntry *entry = &recordShapeTable.entry[heightLog][widthLog];
    bits.shape = entry->shape;
    bits.size = entry->size;
    CharCanvas_InitCommon(self, a, width, height, d, (u32)&charCanvasVtbl1D, *(u32 *)&bits);
}
