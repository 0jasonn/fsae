#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndrecord.h"
#include "engine/sound/sndheap_linear_api.h"
#include "engine/sound/sndlink.h"
#include "engine/sound/snd_payload_record.h"
#include "engine/sound/sndlist.h"
#include "sdk/snd/snd_command.h"

// The sound heap of the sound library (NNS_SndHeap): a frame heap that records its allocations in sections, so that the
// release callback of each block runs when the heap is cleared.

extern "C" {
void *NNS_FndCreateFrmHeapEx(void *base, u32 size, s32 flags);
void NNS_FndDestroyFrmHeap(void *heap);
}

// NNS_SndHeapCreate (0x020c09d8): makes a sound heap in [base, base + size): the record at the 4-byte aligned start and
// a frame heap in the rest after its 0x10 bytes. Returns the heap, or 0 when the range is too small.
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

// NNS_SndHeapDestroy: clears the sound heap, which runs the release callbacks, and destroys its frame heap.
extern "C" void NNS_SndHeapDestroy(SndRecord *record);
void NNS_SndHeapDestroy(SndRecord *record) {
    NNS_SndHeapClear(record);
    NNS_FndDestroyFrmHeap(record->heap);
}

typedef void (*SndPayloadRecordCallback)(void *payload, u32 size, void *data, s32 index);

// NNS_SndHeapClear: calls each payload callback while walking each record entry and its payload list backwards, then
// resets the record heap and rebuilds its initial entry. The command queue is flushed only when a callback ran.
void NNS_SndHeapClear(SndRecord *record) {
    SndList *list;
    u8 *entry;
    s32 callbackCalled;
    u8 *payload;
    SndPayloadRecordBlock *block;
    SndPayloadRecordCallback callback;

    list = (SndList *)record->list;
    callbackCalled = 0;
    entry = NNS_FndGetPrevListObject(list, 0);
    while (entry != 0) {
        payload = NNS_FndGetPrevListObject((SndList *)entry, 0);
        while (payload != 0) {
            block = (SndPayloadRecordBlock *)payload;
            callback = (SndPayloadRecordCallback)block->callback;
            if (callback != 0) {
                callback(payload + 0x20, block->size, block->callbackData, block->callbackIndex);
                callbackCalled = 1;
            }
            payload = NNS_FndGetPrevListObject((SndList *)entry, payload);
        }
        NNS_FndRemoveListObject(list, entry);
        entry = NNS_FndGetPrevListObject(list, 0);
    }
    NNS_FndFreeToFrmHeap((u32 *)record->heap, 3);
    if (callbackCalled != 0) {
        SndSys_FlushAndWait();
    }
    SndRecord_Alloc(record);
}

extern "C" void *NNS_FndAllocFromFrmHeapEx(u32 *heap, u32 size, s32 alignment);

// Allocates size bytes (32-byte aligned) from the sound heap and lists them, with their dispose callback and its
// arguments, in the last section; NULL when full.
void *NNS_SndHeapAlloc(void *record, u32 size, void *callback, void *data, s32 index2) {
    SndRecord *owner = (SndRecord *)record;
    SndPayloadRecordBlock *block;
    u32 allocationSize;
    SndList *list;

    allocationSize = (size + 0x1f) & ~0x1f;
    block = (SndPayloadRecordBlock *)NNS_FndAllocFromFrmHeapEx((u32 *)owner->heap, allocationSize + 0x20, 0x20);
    if (block == NULL) {
        return NULL;
    }
    list = (SndList *)owner->list;
    list = (SndList *)NNS_FndGetPrevListObject(list, NULL);
    block->size = size;
    block->callback = callback;
    block->callbackData = data;
    block->callbackIndex = index2;
    NNS_FndAppendListObject(list, (u8 *)block);
    return (u8 *)block + 0x20;
}

// SndRecord_InitSection (0x020c0b88, provisional name): makes the block list of a new section empty.
void SndRecord_InitSection(void *list) {
    NNS_FndInitList((SndList *)list, 0);
}

// SndRecord_Create: sets the heap of a record, resets its list to 12 entries and allocates the first entry. Returns 1
// when the entry could be allocated.
extern "C" s32 SndRecord_Create(SndRecord *record, void *heap);
s32 SndRecord_Create(SndRecord *record, void *heap) {
    NNS_FndInitList((SndList *)record->list, 0xc);
    record->heap = heap;
    return SndRecord_Alloc(record) != 0;
}

// SndRecord_Alloc: allocates a 0x14-byte entry from the record's heap, resets it and adds it to the list. Returns 1 when
// the entry was allocated, 0 otherwise.
s32 SndRecord_Alloc(SndRecord *record) {
    void *entry;

    entry = NNS_FndAllocFromFrmHeapEx((u32 *)record->heap, 0x14, 4);
    if (entry == 0) {
        return 0;
    }
    SndRecord_InitSection(entry);
    NNS_FndAppendListObject((SndList *)record->list, (u8 *)entry);
    return 1;
}

// SndSys_FlushAndWait: takes the current command tag, flushes the command queue and waits for that command.
void SndSys_FlushAndWait(void) {
    u32 tag;

    tag = SND_GetCurrentCommandTag();
    SND_FlushCommand(1);
    SND_WaitForCommandProc(tag);
}
