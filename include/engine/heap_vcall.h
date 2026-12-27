#ifndef ENGINE_HEAP_VCALL_H
#define ENGINE_HEAP_VCALL_H

#include "engine/entity.h"

extern "C" {
void *NNS_FndAllocFromAllocator(void *heap, s32 size); // vtable slot 0 of the heap
void NNS_FndFreeToAllocator(void *arg, void *obj);
}

#endif
