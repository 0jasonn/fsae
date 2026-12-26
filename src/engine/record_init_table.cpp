#include "engine/functions.h"
#include "global.h"
#include "engine/record_init.h"

extern "C" u8 charCanvasVtblContinuous[];

// Record_InitTable (provisional name): Record_Init with the table charCanvasVtblContinuous as e and b as f.
extern "C" void Record_InitTable(u8 *self, u32 a, u32 b, u32 c, u32 d);
void Record_InitTable(u8 *self, u32 a, u32 b, u32 c, u32 d) {
    Record_Init(self, a, b, c, d, (u32)charCanvasVtblContinuous, b);
}
