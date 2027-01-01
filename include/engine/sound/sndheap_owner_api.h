#ifndef ENGINE_SOUND_SNDHEAP_OWNER_API_H
#define ENGINE_SOUND_SNDHEAP_OWNER_API_H

// Functions defined in src/engine/sndheap_owner*.cpp.

#include "engine/entity.h"

extern "C" {
// The alloc and free function of an allocator (NNSFndAllocatorFunc).
typedef struct NNSFndAllocatorFunc {
    void *(*alloc)(u32 *owner, u32 size);
    void (*free)(u32 *owner, void *block);
} NNSFndAllocatorFunc;
extern const NNSFndAllocatorFunc allocatorHeapFuncs[2]; // expanded heap, OS heap (res_chunk_a.cpp)

void *Allocator_AllocForSDKHeap(u32 *owner, u32 size);
void *Allocator_AllocForExpHeap(u32 *owner, u32 size);
void Allocator_FreeForExpHeap(u32 *owner, void *block);
void Allocator_FreeForSDKHeap(u32 *owner, void *block);
void Allocator_FreeForFrmHeap(void);
void *Allocator_AllocForFrmHeap(u32 *owner, u32 size);
void *Allocator_FreeForUnitHeap(u32 *owner);
void *Allocator_AllocForUnitHeap(u32 *owner, u32 size);
}

#endif
