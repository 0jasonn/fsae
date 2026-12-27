#ifndef ENGINE_SOUND_SNDHEAP_LINEAR_API_H
#define ENGINE_SOUND_SNDHEAP_LINEAR_API_H

// Functions defined in src/engine/sndheap_linear*.cpp.

#include "engine/entity.h"

extern "C" {
void *UnitHeap_PopBlock(void **head);
void NNS_FndFreeToFrmHeap(u32 *heap, u32 flags);
void FrameHeap_FreeHigh(u32 *heap);
void FrameHeap_FreeLow(u32 *heap);
}

#endif
