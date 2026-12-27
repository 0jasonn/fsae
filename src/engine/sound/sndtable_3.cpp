#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndrecord.h"

extern "C" {
void *NNS_FndCreateFrmHeapEx(void *base, u32 size, s32 flags);
void NNS_FndDestroyFrmHeap(void *heap);
}

// NNS_SndHeapCreate: makes a record at the 4-byte aligned start of [base, base + size). Its heap is the rest of the range
// after a 0x10-byte header. Returns the record, or 0 when the range is too small or the heap could not be made.
void *NNS_SndHeapCreate(void *base, u32 size) {
    u32 rounded;
    u32 start;
    u32 end;
    u32 avail;
    void *heap;

    rounded = (u32)base + 3;
    end = (u32)base + size;
    start = rounded & ~3;
    if (start > end) {
        return 0;
    }
    avail = end - start;
    if (avail < 0x10) {
        return 0;
    }
    heap = NNS_FndCreateFrmHeapEx((void *)(start + 0x10), avail - 0x10, 0);
    if (heap == 0) {
        return 0;
    }
    if (SndRecord_Create((SndRecord *)start, heap) != 0) {
        return (void *)start;
    }
    NNS_FndDestroyFrmHeap(heap);
    return 0;
}

// NNS_SndHeapDestroy: clears the record and frees its heap.
extern "C" void NNS_SndHeapDestroy(SndRecord *record);
void NNS_SndHeapDestroy(SndRecord *record) {
    NNS_SndHeapClear(record);
    NNS_FndDestroyFrmHeap(record->heap);
}
