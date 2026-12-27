#include "engine/functions.h"
#include "global.h"
#include "engine/record_init.h"
#include "engine/record_init_sized_api.h"

extern "C" u8 charCanvasVtblLine[];

// NNS_G2dCharCanvasInitForOBJ2DRect (provisional name): CharCanvas_InitCommon with the table charCanvasVtblLine as e and a size of 0x20 when d is 4, else 0x10.
void NNS_G2dCharCanvasInitForOBJ2DRect(u8 *self, u32 a, u32 b, u32 c, u32 d) {
    u32 size;

    size = 0x20;
    if (d != 4) {
        size = 0x10;
    }
    CharCanvas_InitCommon(self, a, b, c, d, (u32)charCanvasVtblLine, size);
}
