#include "engine/functions.h"
#include "global.h"
#include "engine/record_init.h"

extern "C" u8 charCanvasVtblContinuous[];

// NNS_G2dCharCanvasInitForBG (provisional name): CharCanvas_InitCommon with the table charCanvasVtblContinuous as e and b as f.
extern "C" void NNS_G2dCharCanvasInitForBG(u8 *self, u32 a, u32 b, u32 c, u32 d);
void NNS_G2dCharCanvasInitForBG(u8 *self, u32 a, u32 b, u32 c, u32 d) {
    CharCanvas_InitCommon(self, a, b, c, d, (u32)charCanvasVtblContinuous, b);
}
