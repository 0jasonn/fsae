#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndrecord.h"
#include "engine/sound/sndlist.h"
#include "sdk/snd/snd_command.h"

extern "C" {
void *NNS_FndAllocFromFrmHeapEx(void *heap, s32 size, s32 align);
}

// SndRecord_InitSection: resets the count of a list (it is NNS_FndInitList with a count of zero).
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

    entry = NNS_FndAllocFromFrmHeapEx(record->heap, 0x14, 4);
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
