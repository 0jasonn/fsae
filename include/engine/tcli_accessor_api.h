#ifndef ENGINE_TCLI_ACCESSOR_API_H
#define ENGINE_TCLI_ACCESSOR_API_H

// Functions defined in src/engine/tcli_accessor*.cpp.

#include "engine/entity.h"

extern "C" {
void NNS_G2dTextCanvasInit(void *self, u32 canvas, u32 font, u32 hSpace, u32 vSpace);
}

#endif
