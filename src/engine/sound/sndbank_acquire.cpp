#include "engine/sound/sndarchive_api.h"
#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndbank_acquire_api.h"

extern "C" {
u32 NNS_SndArcGetFileAddress(s32 index);
void NNS_SndArcSetFileAddress(s32 index, u32 value);
void *SndArc_LoadFile(s32 index, void *callback, void *data, s32 index2, void *record);
void SndBank_ReleaseSeqData(void *obj, u32 size, void *data, s32 index);
void SndBank_ReleaseBank(void *obj, u32 size, void *data, s32 index);
void SndBank_ReleaseWave(void *obj, u32 size, void *data, s32 index);
}

// The four SndBank_Acquire* functions share one body. They return the table word at index when it is set. Otherwise
// they build the entry with SndArc_LoadFile (the release callback is the argument), and when flag is set they keep the
// result in the table and use the current sound state as data. SndBank_AcquireSeqData and SndBank_AcquireSeqArcData are
// the same code.

// SndBank_AcquireSeqData (SndBank_AcquireSeqData).
extern "C" void *SndBank_AcquireSeqData(s32 index, void *record, s32 flag);
void *SndBank_AcquireSeqData(s32 index, void *record, s32 flag) {
    void *result;
    void *data;

    result = (void *)NNS_SndArcGetFileAddress(index);
    if (result == 0) {
        if (flag == 0) {
            data = 0;
        } else {
            data = NNS_SndArcGetCurrent();
        }
        result = SndArc_LoadFile(index, (void *)SndBank_ReleaseSeqData, data, index, record);
        if (flag != 0 && result != 0) {
            NNS_SndArcSetFileAddress(index, (u32)result);
        }
    }
    return result;
}

// SndBank_AcquireSeqArcData (SndBank_AcquireSeqArcData).
extern "C" void *SndBank_AcquireSeqArcData(s32 index, void *record, s32 flag);
void *SndBank_AcquireSeqArcData(s32 index, void *record, s32 flag) {
    void *result;
    void *data;

    result = (void *)NNS_SndArcGetFileAddress(index);
    if (result == 0) {
        if (flag == 0) {
            data = 0;
        } else {
            data = NNS_SndArcGetCurrent();
        }
        result = SndArc_LoadFile(index, (void *)SndBank_ReleaseSeqData, data, index, record);
        if (flag != 0 && result != 0) {
            NNS_SndArcSetFileAddress(index, (u32)result);
        }
    }
    return result;
}

// SndBank_AcquireBank (SndBank_AcquireBank).
void *SndBank_AcquireBank(s32 index, void *record, s32 flag) {
    void *result;
    void *data;

    result = (void *)NNS_SndArcGetFileAddress(index);
    if (result == 0) {
        if (flag == 0) {
            data = 0;
        } else {
            data = NNS_SndArcGetCurrent();
        }
        result = SndArc_LoadFile(index, (void *)SndBank_ReleaseBank, data, index, record);
        if (flag != 0 && result != 0) {
            NNS_SndArcSetFileAddress(index, (u32)result);
        }
    }
    return result;
}

// SndBank_AcquireWave (SndBank_AcquireWave).
void *SndBank_AcquireWave(s32 index, void *record, s32 flag) {
    void *result;
    void *data;

    result = (void *)NNS_SndArcGetFileAddress(index);
    if (result == 0) {
        if (flag == 0) {
            data = 0;
        } else {
            data = NNS_SndArcGetCurrent();
        }
        result = SndArc_LoadFile(index, (void *)SndBank_ReleaseWave, data, index, record);
        if (flag != 0 && result != 0) {
            NNS_SndArcSetFileAddress(index, (u32)result);
        }
    }
    return result;
}
