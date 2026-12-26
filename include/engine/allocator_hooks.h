#ifndef ENGINE_ALLOCATOR_HOOKS_H
#define ENGINE_ALLOCATOR_HOOKS_H

#include "types.h"

typedef struct WirelessAllocatorHooks {
    void *(*allocate)(void *self, u32 offset, u32 size);
    void (*deallocate)(void *self, void *block);
} WirelessAllocatorHooks;

extern WirelessAllocatorHooks wirelessAllocatorHooks;

#endif
