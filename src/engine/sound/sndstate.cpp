#include "engine/sound/sndarchive_api.h"
#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndstate_lookup_api.h"


extern "C" u32 SndTable_GetWord14(s32 index);
extern "C" s32 SndList_GetEntryCount(void *list);

// SndState_GetBlockWord: returns the word at the offset stored in the block at state+0x98 (0 when that offset is 0).
extern "C" u32 SndState_GetBlockWord(void);
u32 SndState_GetBlockWord(void) {
    u8 *block;
    u8 *word;
    u32 offset;

    block = (u8 *)sndArcState.current->info;
    offset = ((SndArchiveInfo *)block)->seqOffset;
    if (offset == 0) {
        word = 0;
    } else {
        word = block + offset;
    }
    if (word == 0) {
        return 0;
    }
    return *(u32 *)word;
}

// SndState_GetEntryCount: the entry count of the list that entry index of the 0x0c table selects. Returns 0 when
// there is no such entry or list.
extern "C" s32 SndState_GetEntryCount(s32 index);
s32 SndState_GetEntryCount(s32 index) {
    void *obj;
    u32 value;

    obj = SndState_LookupAt0c(index);
    if (obj == 0) {
        return 0;
    }
    value = SndTable_GetWord14(*(s32 *)obj);
    if (value == 0) {
        return 0;
    }
    return SndList_GetEntryCount((void *)value);
}

// SndTable_GetWord10: the size of file index of the archive (0 when index is out of range).
extern "C" u32 SndTable_GetWord10(u32 index);
u32 SndTable_GetWord10(u32 index) {
    SndArchiveBlock *fat = sndArcState.current->block;

    if (index >= fat->count) {
        return 0;
    }
    return fat->entries[index].size;
}
