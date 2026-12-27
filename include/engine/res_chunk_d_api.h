#ifndef ENGINE_RES_CHUNK_D_API_H
#define ENGINE_RES_CHUNK_D_API_H

// Functions defined in src/engine/res_chunk_d*.cpp.

#include "engine/entity.h"
#include "engine/nns_g2d.h"

extern "C" {
void *NNS_G2dFindBinaryBlock(void *file, u32 magic);
void NNS_G2dUnpackNCL(NNSG2dPaletteData *self);
void NNS_G2dUnpackNCG(NNSG2dCharacterData *self);
void NNS_G2dUnpackBGNCG(NNSG2dCharacterData *self);
}

#endif
