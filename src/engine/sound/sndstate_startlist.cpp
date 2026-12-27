#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndlist.h"
#include "engine/sound/sndstate_startlist.h"
#include "engine/sound/sndstate_lookup_api.h"
#include "engine/menusound.h"

extern "C" {
u32 NNS_SndArcGetFileAddress(s32 index);
}

// NNS_SndArcPlayerStartSeqArc: looks the index up in the 0c table (NNS_SndArcGetSeqArcInfo), takes the owner from the table word at
// that entry and the owner's list entry at arg. When all three exist, passes the entry's byte, halfword and byte, the
// entry, the owner, index and arg to SndArc_StartSeqArc. Returns 0 when one of the lookups fails.
s32 NNS_SndArcPlayerStartSeqArc(void *obj, s32 index, s32 arg) {
    MenuSoundEntry *entry;
    void *owner;
    MenuSoundEntry *listEntry;

    entry = (MenuSoundEntry *)NNS_SndArcGetSeqArcInfo(index);
    if (entry == 0) {
        return 0;
    }
    owner = (void *)NNS_SndArcGetFileAddress(entry->fileIndex);
    if (owner == 0) {
        return 0;
    }
    listEntry = (MenuSoundEntry *)NNSi_SndSeqArcGetSeqInfo(owner, arg);
    if (listEntry == 0) {
        return 0;
    }
    return SndArc_StartSeqArc((void * volatile *)obj, listEntry->playerIndex, listEntry->bankIndex, listEntry->playerPriority, listEntry, (MenuSoundData *)owner, index, arg);
}
