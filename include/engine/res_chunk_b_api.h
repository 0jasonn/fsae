#ifndef ENGINE_RES_CHUNK_B_API_H
#define ENGINE_RES_CHUNK_B_API_H

// Functions defined in src/engine/res_chunk_b*.cpp.

#include "engine/entity.h"
#include "engine/res_anim.h"

extern "C" {
u8 *ResTable_GetEnd(NNSG2dCellDataBank *bank);
ResAnimSequence *NNS_G2dGetAnimSequenceByIdx(KnbaBankHeader *bank, u32 index);
void *ResTable_LookupFrom8(u8 *table);
}

#endif
