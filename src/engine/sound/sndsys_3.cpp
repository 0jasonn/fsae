#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndlist.h"
#include "engine/sound/sndsys_api.h"
#include "engine/sound/sndrecord.h"
#include "engine/sound/sndvoice.h"

// NNS_SndPlayerCreateHeap: allocates a heap of size bytes for the player slotIndex (disposed of by SndVoicePool_DisposeHeap), makes
// the record in it and queues it in the player's heap list. Returns 1 on success, 0 otherwise.
s32 NNS_SndPlayerCreateHeap(s32 slotIndex, void *record, u32 size) {
    SndPlayerHeap *heap;
    SndRecord *newRecord;

    heap = (SndPlayerHeap *)NNS_SndHeapAlloc(record, size + 0x14, (void *)SndVoicePool_DisposeHeap, 0, 0);
    if (heap == 0) {
        return 0;
    }
    heap->voice = 0;
    heap->playerIndex = slotIndex;
    heap->record = 0;
    newRecord = (SndRecord *)NNS_SndHeapCreate(heap + 1, size);
    if (newRecord == 0) {
        return 0;
    }
    heap->record = newRecord;
    NNS_FndAppendListObject(&sndPlayerTable[slotIndex].heapList, (u8 *)heap);
    return 1;
}
