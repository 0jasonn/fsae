#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndlist.h"
#include "engine/sound/sndsys_api.h"
#include "engine/sound/sndrecord.h"

extern "C" {
void SndVoicePool_DisposeHeap(void);
extern u8 sndPlayerTable[]; // slot table, 0x24 bytes per slot
}

// Entry created by NNS_SndHeapAlloc. The sub-object at +0x14 is passed to SndHeap_CreateRecord.
typedef struct SndStartEntry {
    /* 00 */ u8 unk_00[8];
    /* 08 */ void *handle; // result of SndHeap_CreateRecord
    /* 0c */ s32 voice;
    /* 10 */ s32 slotIndex;
    /* 14 */ u8 unk_14[4];
} SndStartEntry;

// SndSys_StartSlot: creates an entry (callback SndVoicePool_DisposeHeap), fills in the slot index, takes a handle from
// SndHeap_CreateRecord and registers the entry in slot slotIndex of sndPlayerTable. Returns 1 on success, 0 otherwise.
s32 SndSys_StartSlot(s32 slotIndex, void *record, u32 size) {
    SndStartEntry *entry;
    void *handle;

    entry = (SndStartEntry *)NNS_SndHeapAlloc(record, size + 0x14, (void *)SndVoicePool_DisposeHeap, 0, 0);
    if (entry == 0) {
        return 0;
    }
    entry->voice = 0;
    entry->slotIndex = slotIndex;
    entry->handle = 0;
    handle = SndHeap_CreateRecord(entry->unk_14, size);
    if (handle == 0) {
        return 0;
    }
    entry->handle = handle;
    SndList_Append((SndList *)(sndPlayerTable + slotIndex * 0x24 + 0xc), (u8 *)entry);
    return 1;
}
