#include "engine/functions.h"
#include "global.h"
#include "engine/res_chunk_d_api.h"
#include "engine/nns_g2d.h"

// NNS_G2dGetUnpackedCharacterData (NitroSystem library): finds the RACH chunk, runs NNS_G2dUnpackNCG on its body and
// stores the body in *out. Returns 1 when the chunk exists, otherwise stores 0 and returns 0.
s32 NNS_G2dGetUnpackedCharacterData(void *file, NNSG2dCharacterData **out) {
    NNSG2dBinaryBlockHeader *block;

    block = (NNSG2dBinaryBlockHeader *)NNS_G2dFindBinaryBlock(file, 0x43484152);
    if (block == 0) {
        *out = 0;
        return 0;
    }
    NNS_G2dUnpackNCG((NNSG2dCharacterData *)(block + 1));
    *out = (NNSG2dCharacterData *)(block + 1);
    return 1;
}

// NNS_G2dUnpackNCG (NitroSystem library): adds the body address to the word at +0x14 of the body.
void NNS_G2dUnpackNCG(NNSG2dCharacterData *self) {
    self->pRawData = (void *)((u32)self->pRawData + (u32)self);
}

// NNS_G2dGetUnpackedBGCharacterData (NitroSystem library): as NNS_G2dGetUnpackedCharacterData with NNS_G2dUnpackBGNCG as the setup.
s32 NNS_G2dGetUnpackedBGCharacterData(void *file, NNSG2dCharacterData **out) {
    NNSG2dBinaryBlockHeader *block;

    block = (NNSG2dBinaryBlockHeader *)NNS_G2dFindBinaryBlock(file, 0x43484152);
    if (block == 0) {
        *out = 0;
        return 0;
    }
    NNS_G2dUnpackBGNCG((NNSG2dCharacterData *)(block + 1));
    *out = (NNSG2dCharacterData *)(block + 1);
    return 1;
}

// NNS_G2dUnpackBGNCG (NitroSystem library): the same relocation as NNS_G2dUnpackNCG.
void NNS_G2dUnpackBGNCG(NNSG2dCharacterData *self) {
    self->pRawData = (void *)((u32)self->pRawData + (u32)self);
}

// NNS_G2dGetUnpackedPaletteData (NitroSystem library): as NNS_G2dGetUnpackedCharacterData for the TTLP chunk, with NNS_G2dUnpackNCL
// as the setup.
s32 NNS_G2dGetUnpackedPaletteData(void *file, NNSG2dPaletteData **out) {
    NNSG2dBinaryBlockHeader *block;

    block = (NNSG2dBinaryBlockHeader *)NNS_G2dFindBinaryBlock(file, 0x504c5454);
    if (block == 0) {
        *out = 0;
        return 0;
    }
    NNS_G2dUnpackNCL((NNSG2dPaletteData *)(block + 1));
    *out = (NNSG2dPaletteData *)(block + 1);
    return 1;
}

// NNS_G2dUnpackNCL (NitroSystem library): adds the body address to the word at +0xc of the body.
void NNS_G2dUnpackNCL(NNSG2dPaletteData *self) {
    self->pRawData = (void *)((u32)self->pRawData + (u32)self);
}

// NNS_G2dGetUnpackedScreenData (NitroSystem library): stores the body of the NRCS chunk in *out. Returns 1 when the chunk
// exists, otherwise stores 0 and returns 0.
s32 NNS_G2dGetUnpackedScreenData(void *file, NNSG2dScreenData **out) {
    NNSG2dBinaryBlockHeader *block;

    block = (NNSG2dBinaryBlockHeader *)NNS_G2dFindBinaryBlock(file, 0x5343524e);
    if (block != 0) {
        *out = (NNSG2dScreenData *)(block + 1);
        return 1;
    }
    *out = 0;
    return 0;
}

// NNS_G2dFindBinaryBlock (NitroSystem library): walks the chunks of base (the first chunk at +0xc, the count at +0xe, each
// chunk starts with its magic word and its size at +4) and returns the chunk with the magic, or 0.
void *NNS_G2dFindBinaryBlock(void *file, u32 magic) {
    NNSG2dBinaryFileHeader *header = (NNSG2dBinaryFileHeader *)file;
    u16 count;
    u16 i;
    NNSG2dBinaryBlockHeader *cur;

    cur = (NNSG2dBinaryBlockHeader *)((u8 *)header + header->headerSize);
    count = header->dataBlocks;
    for (i = 0; i < count; i++) {
        if (cur->kind == magic) {
            return cur;
        }
        cur = (NNSG2dBinaryBlockHeader *)((u8 *)cur + cur->size);
    }
    return NULL;
}
