#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndstate_lookup_api.h"
#include "engine/menusound.h"
#include "engine/sound/sndbank_acquire_api.h"

extern "C" {
u32 SndTable_GetWord14(s32 index);
}

// SndState_AcquireSeq: looks the index up in the 08 table (returns 2 when there is no entry). A non-zero result of
// SndState_AcquireBank is returned. Otherwise flag bit 0 selects SndBank_AcquireSeqData (6 when it fails) over the table word
// stored for the entry. The result goes to out when it is not null.
s32 SndState_AcquireSeq(s32 index, u32 flags, void *record, s32 flag, MenuSoundData **out) {
    MenuSoundEntry *entry;
    s32 status;
    void *result;

    entry = (MenuSoundEntry *)SndState_LookupAt08(index);
    if (entry == 0) {
        return 2;
    }
    status = SndState_AcquireBank(entry->bankIndex, flags, record, flag, 0);
    if (status != 0) {
        return status;
    }
    if ((flags & 1) != 0) {
        result = SndBank_AcquireSeqData(entry->fileIndex, record, flag);
        if (result == 0) {
            return 6;
        }
    } else {
        result = (void *)SndTable_GetWord14(entry->fileIndex);
    }
    if (out != 0) {
        *out = (MenuSoundData *)result;
    }
    return 0;
}

// SndState_AcquireAt0c: the same with the 0c table and flag bit 3, using SndBank_AcquireSeqDataB (7 when it fails).
s32 SndState_AcquireAt0c(s32 index, u32 flags, void *record, s32 flag, MenuSoundData **out) {
    MenuSoundEntry *entry;
    void *result;

    entry = (MenuSoundEntry *)SndState_LookupAt0c(index);
    if (entry == 0) {
        return 3;
    }
    if ((flags & 8) != 0) {
        result = SndBank_AcquireSeqDataB(entry->fileIndex, record, flag);
        if (result == 0) {
            return 7;
        }
    } else {
        result = (void *)SndTable_GetWord14(entry->fileIndex);
    }
    if (out != 0) {
        *out = (MenuSoundData *)result;
    }
    return 0;
}
