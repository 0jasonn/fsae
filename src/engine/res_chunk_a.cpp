#include "engine/functions.h"
#include "global.h"
#include "engine/res_chunk_a_api.h"
#include "engine/res_chunk_d_api.h"

extern "C" u8 SndHeapOwner_vtable[];

// ObjRes_Init (ObjRes_Init, provisional name): stores the class table at +0 and the two words a and b at +4 and +8,
// and clears the word at +0xc.
void ObjRes_Init(u8 *self, u32 a, u32 b) {
    *(u8 **)self = SndHeapOwner_vtable;
    *(u32 *)(self + 4) = a;
    *(u32 *)(self + 8) = b;
    *(u32 *)(self + 0xc) = 0;
}

// ResChunk_OpenKNBA (provisional name): NNS_G2dGetUnpackedAnimBank without its wrapper: finds the ABNK block of the file, runs
// NNS_G2dUnpackNAN on its body and stores the body in *out. Returns 1 when the block exists, otherwise stores 0 and returns 0.
extern "C" s32 ResChunk_OpenKNBA(void *file, KnbaBankHeader **out);
s32 ResChunk_OpenKNBA(void *file, KnbaBankHeader **out) {
    NNSG2dBinaryBlockHeader *block;

    block = (NNSG2dBinaryBlockHeader *)NNS_G2dFindBinaryBlock(file, 0x41424e4b);
    if (block == NULL) {
        *out = NULL;
        return 0;
    }
    NNS_G2dUnpackNAN((u8 *)(block + 1));
    *out = (KnbaBankHeader *)(block + 1);
    return 1;
}
