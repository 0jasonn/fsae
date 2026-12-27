#include "engine/functions.h"
#include "global.h"
#include "engine/sound/sndentry.h"
#include "sdk/pm/pm.h"
#include "sdk/snd/snd_util.h"

// SndEntry_Start: starts the entry's timer and, the first time, hooks it into the post-exit callbacks.
extern "C" void SndEntry_Start(SndEntry *entry);
void SndEntry_Start(SndEntry *entry) {
    SND_StartTimer(entry->channelMask, 0, 1 << entry->channelIndex, 0);
    if (((s32)(entry->flags << 30) >> 31) != 0) {
        return;
    }
    PM_PrependPreSleepCallback(entry->exitHookA);
    PM_AppendPostSleepCallback(entry->exitHookB);
    entry->flags |= 2;
}

// SndEntry_StopIfPending: stops the entry when its release is pending (bit 0).
void SndEntry_StopIfPending(SndEntry *entry) {
    if (((s32)(entry->flags << 31) >> 31) != 0) {
        SndEntry_Stop(entry);
    }
}

// Per-channel volume entry: the offset at +4 is added to the entry's volume base.
typedef struct SndVolumeDesc {
    /* 00 */ u32 unk_00;
    /* 04 */ s32 offset;
} SndVolumeDesc;

extern "C" SndVolumeDesc sndChannelVolumeTable[];

// SndEntry_ApplyVolumes: stores the volume base and sets the volume of each of the entry's channels from the base plus the
// channel's offset.
void SndEntry_ApplyVolumes(SndEntry *entry, s32 volumeBase) {
    u8 channel;
    s32 i;
    s32 volume;

    entry->volumeBase = volumeBase;
    for (i = 0; i < entry->channelCount; i++) {
        channel = entry->channels[i];
        volume = SND_CalcChannelVolume(entry->volumeBase + sndChannelVolumeTable[channel].offset);
        SND_SetChannelVolume(1 << channel, volume & 0xff, volume >> 8);
    }
}

extern "C" {
extern u8 sndEntryActiveList[]; // list that released entries are removed from
extern u32 data_02184814;
extern u32 sndCaptureState;
}

// SndEntry_Stop: stops a started entry (timer off, hooks removed, flags cleared, command queue flushed) and then
// releases it.
void SndEntry_Stop(SndEntry *entry) {
    u32 tag;

    if (((s32)(entry->flags << 30) >> 31) != 0) {
        SND_StopTimer(entry->channelMask, 0, 1 << entry->channelIndex, 0);
        PM_DeletePreSleepCallback(entry->exitHookA);
        PM_DeletePostSleepCallback(entry->exitHookB);
        entry->flags &= ~2;
        tag = SND_GetCurrentCommandTag();
        SND_FlushCommand(1);
        SND_WaitForCommandProc(tag);
    }
    SndEntry_Release(entry);
}

// SndEntry_Release: clears the channel's bit in word 4, removes the entry from the list and clears the release-pending
// flag.
void SndEntry_Release(SndEntry *entry) {
    SndChannel_ClearWord4(entry->channelIndex);
    NNS_FndRemoveListObject(sndEntryActiveList, entry);
    entry->flags &= ~1;
}

// SndCapture_Init: clears two state words.
extern "C" void SndCapture_Init(void);
void SndCapture_Init(void) {
    data_02184814 = 0;
    sndCaptureState = 0;
}
