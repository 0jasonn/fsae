#include "engine/functions.h"
#include "global.h"
#include "engine/record_init.h"

extern "C" u8 charCanvasVtblContinuous[];

// NNS_G2dCharCanvasInitForBG (0x020c5f1c): canvas on BG characters, whose cells follow each other row by row.
extern "C" void NNS_G2dCharCanvasInitForBG(u8 *self, u32 a, u32 b, u32 c, u32 d);
void NNS_G2dCharCanvasInitForBG(u8 *self, u32 a, u32 b, u32 c, u32 d) {
    CharCanvas_InitCommon(self, a, b, c, d, (u32)charCanvasVtblContinuous, b);
}
