#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndbank_wave_api.h"
#include "sdk/snd/snd_bank.h"
#include "engine/sound/sndrecord.h"
#include "sdk/snd/obj_get38_api.h"
#include "sdk/os/dc_cache.h"
#include "engine/sound/sndtable_api.h"

extern "C" {
void SND_InvalidateWaveData(void *obj, void *end);
}

// SndBank_ReleaseWaveData: when the wave address stored for index is obj, clears it, then invalidates obj's wave data
// for size bytes.
void SndBank_ReleaseWaveData(void *obj, u32 size, void *table, s32 index) {
    if (obj == SND_GetWaveDataAddress((SndWaveArc *)table, index)) {
        SND_SetWaveDataAddress((SndWaveArc *)table, index, 0);
    }
    SND_InvalidateWaveData(obj, (u8 *)obj + size);
}

// SndBank_LoadWaveData (0x020c14d8, provisional name): loads wave waveNo of the wave archive when it is not loaded yet: the data runs from the wave's file offset (kept in
// the second half of the offset table) to the next one, or to the end of the file for the last wave. Returns TRUE when
// the wave is loaded.
BOOL SndBank_LoadWaveData(void *table, s32 waveNo, s32 fileIndex, void *record) {
    void *buffer;
    s32 size;
    u32 end;
    s32 index;
    u32 start;
    u32 count;
    SndWaveArc *waveArc = (SndWaveArc *)table;

    if (SND_GetWaveDataAddress(waveArc, waveNo) != 0) {
        return 1;
    }
    count = SND_GetWaveDataCount(waveArc);
    index = waveArc->waveCount + waveNo;
    start = waveArc->waveAddress[index];
    if (waveNo < count - 1) {
        end = waveArc->waveAddress[index + 1];
    } else {
        end = ((u32 *)waveArc->unk_00)[2];
    }
    size = end - start;
    if (record == 0) {
        return 0;
    }
    buffer = NNS_SndHeapAlloc(record, size + 0x20, (void *)SndBank_ReleaseWaveData, waveArc, waveNo);
    if (buffer == 0) {
        return 0;
    }
    if (size != SndTable_ReadBlock(fileIndex, buffer, size, start)) {
        return 0;
    }
    DC_StoreRange(buffer, size);
    SND_SetWaveDataAddress(waveArc, waveNo, (u32)buffer);
    return 1;
}
