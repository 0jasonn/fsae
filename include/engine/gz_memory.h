#ifndef ENGINE_GZ_MEMORY_H
#define ENGINE_GZ_MEMORY_H

#include "types.h"
#include "sdk/os/os_arena.h"

namespace Gz {
namespace Memory {

// Gz::Memory::GzAllocator: a heap (the heap pointer is at +0) over a block taken from the main arena
typedef struct GzAllocator {
    /* 00 */ void *heap;
} GzAllocator;

}
}

extern "C" {
// Arena and heap calls (dsd names where the library name is not known)
void *NNS_FndCreateExpHeapEx(void *block, u32 size, u16 flags);
void *NNS_FndAllocFromExpHeapEx(void *heap, u32 size, u32 align);
void NNS_FndFreeToExpHeap(void *heap, void *block, s32 flags);
void Gz_Memory_GzAllocator_init(Gz::Memory::GzAllocator *self, s32 unused);
void *GlobalAlloc(u32 size); // 4-byte alignment; free with GlobalFree
void SetGlobalAllocator(void *allocator);
extern Gz::Memory::GzAllocator *gzGlobalAllocator; // the global allocator that EL_GetGlobalAdr and the wrappers use
}

#endif
