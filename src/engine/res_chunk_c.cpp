#include "engine/functions.h"
#include "engine/res_table_reloc_api.h"
#include "global.h"
#include "engine/res_chunk_c_api.h"
#include "engine/res_chunk_d_api.h"
#include "engine/nns_g2d.h"

// NNS_G2dGetUnpackedCellBank (NitroSystem library): as ResChunk_OpenKNBA for the KBEC chunk, with NNS_G2dUnpackNCE as the
// setup of the body.
s32 NNS_G2dGetUnpackedCellBank(void *file, NNSG2dCellDataBank **out) {
    NNSG2dBinaryBlockHeader *block;

    block = (NNSG2dBinaryBlockHeader *)NNS_G2dFindBinaryBlock(file, 0x4345424b);
    if (block == NULL) {
        *out = NULL;
        return 0;
    }
    NNS_G2dUnpackNCE((NNSG2dCellDataBank *)(block + 1));
    *out = (NNSG2dCellDataBank *)(block + 1);
    return 1;
}

// NNS_G2dGetCellDataByIdx (NitroSystem library): the entry at index, or 0 when index is not below the count at +0.
// Entries are 0x10 bytes when bit 0 of the flags at +2 is set, 8 bytes otherwise.
NNSG2dCellData *NNS_G2dGetCellDataByIdx(NNSG2dCellDataBank *bank, u32 index) {
    u16 flags;
    u8 *base;

    if (index >= bank->numCells) {
        return NULL;
    }
    flags = bank->cellBankAttr;
    base = (u8 *)bank->cells;
    if (flags & 1) {
        return (NNSG2dCellData *)(base + (index << 4));
    }
    return (NNSG2dCellData *)(base + (index << 3));
}
