#include "engine/functions.h"
#include "global.h"
#include "engine/res_chunk_d_api.h"
#include "engine/nns_g2d.h"

// NNS_G2dGetUnpackedCharacterData (NitroSystem library): finds the RACH chunk, runs NNS_G2dUnpackNCG on its body and
// stores the body in *out. Returns 1 when the chunk exists, otherwise stores 0 and returns 0.
s32 NNS_G2dGetUnpackedCharacterData(void *file, NNSG2dCharacterData **out) {
    u8 *chunk;

    chunk = (u8 *)NNS_G2dFindBinaryBlock((u8 *)file, 0x43484152);
    if (chunk == 0) {
        *out = 0;
        return 0;
    }
    NNS_G2dUnpackNCG(chunk + 8);
    *out = (NNSG2dCharacterData *)(chunk + 8);
    return 1;
}

// NNS_G2dUnpackNCG (NitroSystem library): adds the body address to the word at +0x14 of the body.
void NNS_G2dUnpackNCG(u8 *self) {
    *(u32 *)(self + 0x14) += (u32)self;
}

// NNS_G2dGetUnpackedBGCharacterData (NitroSystem library): as NNS_G2dGetUnpackedCharacterData with NNS_G2dUnpackBGNCG as the setup.
s32 NNS_G2dGetUnpackedBGCharacterData(void *file, NNSG2dCharacterData **out) {
    u8 *chunk;

    chunk = (u8 *)NNS_G2dFindBinaryBlock((u8 *)file, 0x43484152);
    if (chunk == 0) {
        *out = 0;
        return 0;
    }
    NNS_G2dUnpackBGNCG(chunk + 8);
    *out = (NNSG2dCharacterData *)(chunk + 8);
    return 1;
}

// NNS_G2dUnpackBGNCG (NitroSystem library): the same relocation as NNS_G2dUnpackNCG.
void NNS_G2dUnpackBGNCG(u8 *self) {
    *(u32 *)(self + 0x14) += (u32)self;
}

// NNS_G2dGetUnpackedPaletteData (NitroSystem library): as NNS_G2dGetUnpackedCharacterData for the TTLP chunk, with NNS_G2dUnpackNCL
// as the setup.
s32 NNS_G2dGetUnpackedPaletteData(void *file, NNSG2dPaletteData **out) {
    u8 *chunk;

    chunk = (u8 *)NNS_G2dFindBinaryBlock((u8 *)file, 0x504c5454);
    if (chunk == 0) {
        *out = 0;
        return 0;
    }
    NNS_G2dUnpackNCL(chunk + 8);
    *out = (NNSG2dPaletteData *)(chunk + 8);
    return 1;
}

// NNS_G2dUnpackNCL (NitroSystem library): adds the body address to the word at +0xc of the body.
void NNS_G2dUnpackNCL(u8 *self) {
    *(u32 *)(self + 0xc) += (u32)self;
}

// NNS_G2dGetUnpackedScreenData (NitroSystem library): stores the body of the NRCS chunk in *out. Returns 1 when the chunk
// exists, otherwise stores 0 and returns 0.
s32 NNS_G2dGetUnpackedScreenData(void *file, NNSG2dScreenData **out) {
    u8 *chunk;

    chunk = (u8 *)NNS_G2dFindBinaryBlock((u8 *)file, 0x5343524e);
    if (chunk != 0) {
        *out = (NNSG2dScreenData *)(chunk + 8);
        return 1;
    }
    *out = 0;
    return 0;
}

// NNS_G2dFindBinaryBlock (NitroSystem library): walks the chunks of base (the first chunk at +0xc, the count at +0xe, each
// chunk starts with its magic word and its size at +4) and returns the chunk with the magic, or 0.
void *NNS_G2dFindBinaryBlock(u8 *base, u32 magic) {
    u16 count;
    u16 i;
    u8 *cur;

    cur = base + *(u16 *)(base + 0xc);
    count = *(u16 *)(base + 0xe);
    for (i = 0; i < count; i++) {
        if (*(u32 *)cur == magic) {
            return cur;
        }
        cur += *(u32 *)(cur + 4);
    }
    return 0;
}
