#include "engine/functions.h"
#include "engine/res_table_reloc_api.h"
#include "global.h"
#include "engine/res_chunk_c_api.h"
#include "engine/res_chunk_d_api.h"
#include "engine/nns_g2d.h"

// NNS_G2dGetUnpackedCellBank (NitroSystem library): as ResChunk_OpenKNBA for the KBEC chunk, with NNS_G2dUnpackNCE as the
// setup of the body.
s32 NNS_G2dGetUnpackedCellBank(void *file, u8 **out) {
    u8 *chunk;

    chunk = (u8 *)NNS_G2dFindBinaryBlock((u8 *)file, 0x4345424b);
    if (chunk == 0) {
        *out = 0;
        return 0;
    }
    NNS_G2dUnpackNCE(chunk + 8);
    *out = chunk + 8;
    return 1;
}

// NNS_G2dGetCellDataByIdx (NitroSystem library): the entry at index, or 0 when index is not below the count at +0.
// Entries are 0x10 bytes when bit 0 of the flags at +2 is set, 8 bytes otherwise.
u8 *NNS_G2dGetCellDataByIdx(u8 *table, u32 index) {
    u16 flags;
    u8 *base;

    if (index >= *(u16 *)table) {
        return 0;
    }
    flags = *(u16 *)(table + 2);
    base = *(u8 **)(table + 4);
    if (flags & 1) {
        return base + (index << 4);
    }
    return base + (index << 3);
}
