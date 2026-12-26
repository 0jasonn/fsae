#ifndef ENGINE_RES_CHUNK_D_API_H
#define ENGINE_RES_CHUNK_D_API_H

// Functions defined in src/engine/res_chunk_d*.cpp.

#include "engine/entity.h"

extern "C" {
void *NNS_G2dFindBinaryBlock(u8 *base, u32 magic);
void NNS_G2dUnpackNCL(u8 *self);
void NNS_G2dUnpackNCG(u8 *self);
void NNS_G2dUnpackBGNCG(u8 *self);
}

#endif
