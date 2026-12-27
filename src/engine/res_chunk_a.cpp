#include "engine/functions.h"
#include "global.h"
#include "engine/res_chunk_a_api.h"
#include "engine/res_chunk_d_api.h"

extern "C" u8 Allocator_sdkHeapFuncs[];

// Memory interface of the NNS libraries (NNSFndAllocator): function table, heap and two parameters
typedef struct NNSFndAllocator {
    const void *vtbl; // 0x00
    u32 heap;         // 0x04: heap, or the heap id for the OS heap
    u32 param1;       // 0x08: alignment, or the arena for the OS heap
    u32 param2;       // 0x0c
} NNSFndAllocator;

// NNS_FndInitAllocatorForSDKHeap (NNS_FndInitAllocatorForSDKHeap, provisional name): stores the class table at +0 and the two words a and b at +4 and +8,
// and clears the word at +0xc.
void NNS_FndInitAllocatorForSDKHeap(u8 *self, u32 a, u32 b) {
    ((NNSFndAllocator *)self)->vtbl = Allocator_sdkHeapFuncs;
    ((NNSFndAllocator *)self)->heap = a;
    ((NNSFndAllocator *)self)->param1 = b;
    ((NNSFndAllocator *)self)->param2 = 0;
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
