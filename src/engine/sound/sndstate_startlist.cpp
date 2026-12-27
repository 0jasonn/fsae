#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndlist.h"
#include "engine/sound/sndstate_startlist.h"
#include "engine/sound/sndstate_lookup_api.h"
#include "engine/menusound.h"

extern "C" {
u32 SndTable_GetWord14(s32 index);
}

// SndState_StartEntryList: looks the index up in the 0c table (SndState_LookupAt0c), takes the owner from the table word at
// that entry and the owner's list entry at arg. When all three exist, passes the entry's byte, halfword and byte, the
// entry, the owner, index and arg to SndState_StartEntryOwned. Returns 0 when one of the lookups fails.
s32 SndState_StartEntryList(void *obj, s32 index, s32 arg) {
    MenuSoundEntry *entry;
    void *owner;
    MenuSoundEntry *listEntry;

    entry = (MenuSoundEntry *)SndState_LookupAt0c(index);
    if (entry == 0) {
        return 0;
    }
    owner = (void *)SndTable_GetWord14(entry->fileIndex);
    if (owner == 0) {
        return 0;
    }
    listEntry = (MenuSoundEntry *)SndList_GetEntry(owner, arg);
    if (listEntry == 0) {
        return 0;
    }
    return SndState_StartEntryOwned((void * volatile *)obj, listEntry->playerIndex, listEntry->bankIndex, listEntry->playerPriority, listEntry, (MenuSoundData *)owner, index, arg);
}
