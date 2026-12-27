#include "engine/sound/sndarchive_api.h"
#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndstate_lookup_api.h"


extern "C" u32 NNS_SndArcGetFileAddress(s32 index);
extern "C" s32 NNSi_SndSeqArcGetSeqCount(void *list);

// NNS_SndArcGetSeqCount: returns the word at the offset stored in the block at state+0x98 (0 when that offset is 0).
extern "C" u32 NNS_SndArcGetSeqCount(void);
u32 NNS_SndArcGetSeqCount(void) {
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

// NNS_SndArcGetSeqArcSeqCount: the entry count of the list that entry index of the 0x0c table selects. Returns 0 when
// there is no such entry or list.
extern "C" s32 NNS_SndArcGetSeqArcSeqCount(s32 index);
s32 NNS_SndArcGetSeqArcSeqCount(s32 index) {
    void *obj;
    u32 value;

    obj = NNS_SndArcGetSeqArcInfo(index);
    if (obj == 0) {
        return 0;
    }
    value = NNS_SndArcGetFileAddress(*(s32 *)obj);
    if (value == 0) {
        return 0;
    }
    return NNSi_SndSeqArcGetSeqCount((void *)value);
}

// NNS_SndArcGetFileSize: the size of file index of the archive (0 when index is out of range).
extern "C" u32 NNS_SndArcGetFileSize(u32 index);
u32 NNS_SndArcGetFileSize(u32 index) {
    SndArchiveBlock *fat = sndArcState.current->block;

    if (index >= fat->count) {
        return 0;
    }
    return fat->entries[index].size;
}
