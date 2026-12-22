#ifndef ENGINE_HEAP_VCALL_H
#define ENGINE_HEAP_VCALL_H

#include "engine/entity.h"

extern "C" {
void *Heap_VirtualAlloc(void *heap, s32 size); // vtable slot 0 of the heap
void Heap_VirtualFree(void *arg, void *obj);
}

#endif
