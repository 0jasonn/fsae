#ifndef ENGINE_RES_CHUNK_C_API_H
#define ENGINE_RES_CHUNK_C_API_H

// Functions defined in src/engine/res_chunk_c*.cpp.

#include "engine/entity.h"
#include "engine/cell_to_oams.h"

extern "C" {
NNSG2dCellData *NNS_G2dGetCellDataByIdx(NNSG2dCellDataBank *bank, u32 index);
}

#endif
