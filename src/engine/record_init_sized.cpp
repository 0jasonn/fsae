#include "engine/functions.h"
#include "global.h"
#include "engine/record_init.h"
#include "engine/record_init_sized_api.h"

extern "C" u8 charCanvasVtblLine[];

// NNS_G2dCharCanvasInitForOBJ2DRect (0x020c5fcc): canvas on the characters of OBJs in 2D mapping, where a row of the
// character memory has 0x20 cells of 4 bits or 0x10 cells of 8 bits.
void NNS_G2dCharCanvasInitForOBJ2DRect(u8 *self, u32 a, u32 b, u32 c, u32 d) {
    u32 size;

    size = 0x20;
    if (d != 4) {
        size = 0x10;
    }
    CharCanvas_InitCommon(self, a, b, c, d, (u32)charCanvasVtblLine, size);
}
