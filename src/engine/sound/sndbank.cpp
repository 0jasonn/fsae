#include "engine/sound/sndarchive_api.h"
#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndbank_api.h"
#include "sdk/snd/snd_bank.h"

extern "C" {
void SND_InvalidateSeqData(void *obj, void *end);
void SND_InvalidateBankData(void *obj, void *end);
void SND_InvalidateWaveData(void *obj, void *end);
}

extern "C" u32 NNS_SndArcGetFileAddress(s32 index);
extern "C" void NNS_SndArcSetFileAddress(s32 index, u32 value);

// SndBank_Detach: when data is not null, disables interrupts, exchanges the current archive pointer with data, and clears the table
// entry at index when it belongs to obj. Then the pointer is restored and the interrupts too.
void SndBank_Detach(void *obj, void *data, s32 index) {
    SndArchive *saved;
    u32 irq;

    if (data == 0) {
        return;
    }
    irq = OS_DisableInterrupts();
    saved = NNS_SndArcSetCurrent((SndArchive *)data);
    if ((u32)obj == NNS_SndArcGetFileAddress(index)) {
        NNS_SndArcSetFileAddress(index, 0);
    }
    NNS_SndArcSetCurrent(saved);
    OS_RestoreInterrupts(irq);
}

// SndBank_ReleaseSeqData: detaches obj, then invalidates its sequence data for size bytes.
extern "C" void SndBank_ReleaseSeqData(void *obj, u32 size, void *data, s32 index);
void SndBank_ReleaseSeqData(void *obj, u32 size, void *data, s32 index) {
    SndBank_Detach(obj, data, index);
    SND_InvalidateSeqData(obj, (u8 *)obj + size);
}

// SndBank_ReleaseBank: detaches obj, invalidates its bank data for size bytes and destroys the bank.
extern "C" void SndBank_ReleaseBank(void *obj, u32 size, void *data, s32 index);
void SndBank_ReleaseBank(void *obj, u32 size, void *data, s32 index) {
    SndBank_Detach(obj, data, index);
    SND_InvalidateBankData(obj, (u8 *)obj + size);
    SND_DestroyBank((SndBank *)obj);
}

// SndBank_ReleaseWave: detaches obj, invalidates its wave data for size bytes and destroys the wave archive.
extern "C" void SndBank_ReleaseWave(void *obj, u32 size, void *data, s32 index);
void SndBank_ReleaseWave(void *obj, u32 size, void *data, s32 index) {
    SndBank_Detach(obj, data, index);
    SND_InvalidateWaveData(obj, (u8 *)obj + size);
    SND_DestroyWaveArc((SndWaveArc *)obj);
}

// SndBank_ReleaseWaveArc: detaches obj and destroys its wave archive (the second argument is not used).
void SndBank_ReleaseWaveArc(void *obj, s32 unused, void *data, s32 index) {
    SndBank_Detach(obj, data, index);
    SND_DestroyWaveArc((SndWaveArc *)obj);
}
