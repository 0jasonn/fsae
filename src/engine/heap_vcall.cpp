#include "engine/functions.h"
#include "global.h"
#include "engine/heap_vcall.h"

// NNS_FndFreeToAllocator (NNS_FndFreeToAllocator, provisional name): calls slot 1 of the heap object's vtable with the block.
void NNS_FndFreeToAllocator(void *heap, void *block) {
    void **vtable;

    vtable = *(void ***)heap;
    ((void (*)(void *, void *))vtable[1])(heap, block);
}
