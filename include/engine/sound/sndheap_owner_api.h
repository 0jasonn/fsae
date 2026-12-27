#ifndef ENGINE_SOUND_SNDHEAP_OWNER_API_H
#define ENGINE_SOUND_SNDHEAP_OWNER_API_H

// Functions defined in src/engine/sndheap_owner*.cpp.

#include "engine/entity.h"

extern "C" {
void *Allocator_AllocForSDKHeap(u32 *owner, u32 size);
void *Allocator_AllocForExpHeap(u32 *owner, u32 size);
void Allocator_FreeForExpHeap(u32 *owner, u8 *block);
void Allocator_FreeForSDKHeap(u32 *owner, u32 block);
void Allocator_FreeForFrmHeap(void);
void *Allocator_AllocForFrmHeap(u32 *owner, u32 size);
void *Allocator_FreeForUnitHeap(u32 *owner);
void *Allocator_AllocForUnitHeap(u32 *owner, u32 size);
}

#endif
