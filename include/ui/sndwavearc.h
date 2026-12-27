#ifndef UI_SNDWAVEARC_H
#define UI_SNDWAVEARC_H

#include "engine/functions.h"
#include "engine/sound/sndrecord.h"
#include "engine/sound/sndtable_api.h"
#include "engine/sound/sndarchive_api.h"
#include "sdk/os/os_interrupts.h"
#include "sdk/os/dc_cache.h"
#include "sdk/os/os_irq.h"
#include "sdk/snd/snd_bank.h"

extern s32 data_021848b4[]; // header of the archive being read (0x3c bytes)

extern "C" {
u32 NNS_SndArcGetFileAddress(s32 index);
void NNS_SndArcSetFileAddress(s32 index, u32 value);
void *SndBank_AcquireWaveArc(s32 index, void *record, s32 flag);
}

#endif
