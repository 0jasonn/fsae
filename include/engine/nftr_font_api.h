#ifndef ENGINE_NFTR_FONT_API_H
#define ENGINE_NFTR_FONT_API_H

// Functions defined in src/engine/nftr_font*.cpp.

#include "engine/entity.h"
#include "engine/nns_g2d.h"

extern "C" {
void NftrFont_Relocate(NNSG2dBinaryFileHeader *file);
}

#endif
