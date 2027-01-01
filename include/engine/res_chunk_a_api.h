#ifndef ENGINE_RES_CHUNK_A_API_H
#define ENGINE_RES_CHUNK_A_API_H

// Functions defined in src/engine/res_chunk_a*.cpp.

#include "engine/entity.h"

extern "C" {
void NNS_FndInitAllocatorForExpHeap(u8 *self, u32 heap, u32 alignment);
}

#endif
