#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndstate_lookup_api.h"
#include "engine/menusound.h"
#include "engine/sound/sndbank_acquire_api.h"

extern "C" {
u32 NNS_SndArcGetFileAddress(s32 index);
}

// NNSi_SndArcLoadSeq: looks the index up in the 08 table (returns 2 when there is no entry). A non-zero result of
// NNSi_SndArcLoadBank is returned. Otherwise flag bit 0 selects SndBank_AcquireSeqData (6 when it fails) over the table word
// stored for the entry. The result goes to out when it is not null.
s32 NNSi_SndArcLoadSeq(s32 index, u32 flags, void *record, s32 flag, MenuSoundData **out) {
    MenuSoundEntry *entry;
    s32 status;
    void *result;

    entry = (MenuSoundEntry *)NNS_SndArcGetSeqInfo(index);
    if (entry == 0) {
        return 2;
    }
    status = NNSi_SndArcLoadBank(entry->bankIndex, flags, record, flag, 0);
    if (status != 0) {
        return status;
    }
    if ((flags & 1) != 0) {
        result = SndBank_AcquireSeqData(entry->fileIndex, record, flag);
        if (result == 0) {
            return 6;
        }
    } else {
        result = (void *)NNS_SndArcGetFileAddress(entry->fileIndex);
    }
    if (out != 0) {
        *out = (MenuSoundData *)result;
    }
    return 0;
}

// NNSi_SndArcLoadSeqArc: the same with the 0c table and flag bit 3, using SndBank_AcquireSeqArcData (7 when it fails).
s32 NNSi_SndArcLoadSeqArc(s32 index, u32 flags, void *record, s32 flag, MenuSoundData **out) {
    MenuSoundEntry *entry;
    void *result;

    entry = (MenuSoundEntry *)NNS_SndArcGetSeqArcInfo(index);
    if (entry == 0) {
        return 3;
    }
    if ((flags & 8) != 0) {
        result = SndBank_AcquireSeqArcData(entry->fileIndex, record, flag);
        if (result == 0) {
            return 7;
        }
    } else {
        result = (void *)NNS_SndArcGetFileAddress(entry->fileIndex);
    }
    if (out != 0) {
        *out = (MenuSoundData *)result;
    }
    return 0;
}
