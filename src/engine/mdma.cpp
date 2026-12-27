#include "engine/functions.h"
#include "sdk/mi/mi_uncompress.h"
#include "game/zmem.h"
#include "global.h"
#include "actor/object/tama11.h"

#include "engine/vblank_request.h"

// Command records in mdmaQueue: a 4 byte source, a 4 byte destination and a 2 byte size (little endian), 10 bytes in
// all. The copy functions take a record and return the one after it.

// Copies the record's block with MIi_CpuCopyFast.
unsigned char *mdma(unsigned char *record) {
    u32 src;
    u32 dst;
    u32 size;

    src = record[0] + (record[1] << 8) + (record[2] << 16) + (record[3] << 24);
    dst = record[4] + (record[5] << 8) + (record[6] << 16) + (record[7] << 24);
    size = record[8] + (record[9] << 8);
    MIi_CpuCopyFast((const void *)src, (void *)dst, size);
    return record + 10;
}

// Returns TRUE while the current half of mdmaQueue has room for one more record.
BOOL MdmaCheck(void) {
    return mdmaQueueWritePtr < (u32)(mdmaQueue + (drawBufferIndex << 8) + 0xf6);
}

// Copies the record's block, then frees its source with zFree.
unsigned char *mdma_zMalloc(unsigned char *record) {
    u32 src;
    u32 dst;
    u32 size;

    src = record[0] + (record[1] << 8) + (record[2] << 16) + (record[3] << 24);
    dst = record[4] + (record[5] << 8) + (record[6] << 16) + (record[7] << 24);
    size = record[8] + (record[9] << 8);
    MIi_CpuCopyFast((const void *)src, (void *)dst, size);
    zFree((void *)src);
    return record + 10;
}

// Decompresses the LZ16 block of the record into its destination (the size is not used).
unsigned char *mdma_forComp(unsigned char *record) {
    u32 src;
    u32 dst;

    src = record[0] + (record[1] << 8) + (record[2] << 16) + (record[3] << 24);
    dst = record[4] + (record[5] << 8) + (record[6] << 16) + (record[7] << 24);
    MI_UncompressLZ16((const void *)src, (void *)dst);
    return record + 10;
}
