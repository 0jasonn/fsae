#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "engine/sound/sndchannel_api.h"
#include "engine/sndpcm.h"
#include "sdk/snd/snd_command.h"
#include "sdk/snd/snd_work.h"

// Sound channels of the sound library: the locks of the hardware channels, the capture and alarm masks
// (sndResourceLocks), and the PCM players that play wave data on one channel each (sndPcmPlayerTable).

extern "C" {
void SND_LockChannel(u32 mask, u32 flag);
void SND_UnlockChannel(u32 mask, u32 flag);
}

// Book-keeping words of the sound channels: +0 and +4 are masks, +8 the locked channels. The PCM players
// are in sndPcmPlayerTable, one per channel.
typedef struct SndChannelBits {
    u32 captureMask;
    u32 alarmMask;
    u32 locked;
} SndChannelBits;
extern SndChannelBits sndResourceLocks;

// SndChannel_TryLock (0x020bf418): locks the channels of the mask unless one of them is already locked. Zero is
// accepted without locking.
s32 SndChannel_TryLock(u32 mask) {
    if (mask == 0) {
        return 1;
    }
    if (mask & sndResourceLocks.locked) {
        return 0;
    }
    SND_LockChannel(mask, 0);
    sndResourceLocks.locked |= mask;
    return 1;
}

// SndChannel_Unlock (0x020bf45c): unlocks the channels of the mask.
extern "C" void SndChannel_Unlock(u32 mask);
void SndChannel_Unlock(u32 mask) {
    if (mask == 0) {
        return;
    }
    SND_UnlockChannel(mask, 0);
    sndResourceLocks.locked &= ~mask;
}

// SndChannel_ClearWord0 (0x020bf48c): clears the bits of the mask in word 0.
extern "C" void SndChannel_ClearWord0(u32 mask);
void SndChannel_ClearWord0(u32 mask) {
    sndResourceLocks.captureMask &= ~mask;
}

// SndChannel_ClearWord4 (0x020bf4a8): clears the bit of the channel index in word 4.
extern "C" void SndChannel_ClearWord4(u32 index);
void SndChannel_ClearWord4(u32 index) {
    sndResourceLocks.alarmMask &= ~(1 << index);
}

// SndChannel_Reset (0x020bf4c8): clears the three book-keeping words.
extern "C" void SndChannel_Reset(void);
void SndChannel_Reset(void) {
    sndResourceLocks.locked = 0;
    sndResourceLocks.captureMask = 0;
    sndResourceLocks.alarmMask = 0;
}

// SndChannel_Reserve (0x020bf4e4): locks the channel of the index and returns its PCM player (0 when the
// channel is busy).
SndPcmPlayer *SndChannel_Reserve(u32 index) {
    SndPcmPlayer *entry;

    if (SndChannel_TryLock(1 << index) == 0) {
        return 0;
    }
    entry = &sndPcmPlayerTable[index];
    entry->channel = index;
    entry->playing = 0;
    return entry;
}

// SndChannel_UnlockIndex (0x020bf528): unlocks the channel of the player.
void SndChannel_UnlockIndex(SndPcmPlayer *player) {
    SndChannel_Unlock(1 << player->channel);
}

// SndPcmPlayer_Start (0x020bf540): sets up a hardware PCM channel (format 0 = PCM8, 1 = PCM16, 2 = ADPCM; the loop
// start and length are counted in words), starts its timer and records the playing state and the command tag.
s32 SndPcmPlayer_Start(SndPcmPlayer *self, s32 format, const void *data, s32 repeat, s32 loopStart, s32 length,
                       s32 rate, s32 volume, s32 divisor, s32 pan) {
    s32 start;
    s32 words;
    u64 timer;

    switch (format) {
    case 2:
        start = loopStart >> 3;
        words = (length >> 3) - start;
        break;
    case 0:
        start = loopStart >> 2;
        words = (length >> 2) - start;
        break;
    case 1:
        start = loopStart >> 1;
        words = (length >> 1) - start;
        break;
    }
    timer = 0x7fd87f8000ULL / rate / divisor;
    if (timer < 0x10) {
        timer = 0x10;
    } else if (timer > 0xffff) {
        timer = 0xffff;
    }
    SND_SetupChannelPcm(self->channel, format, data, repeat ? 1 : 2, start, words, volume, 0, (s32)timer, pan);
    SND_StartTimer(1 << self->channel, 0, 0, 0);
    self->playing = 1;
    self->finished = 0;
    self->tag = SND_GetCurrentCommandTag();
    self->rate = rate;
    return 1;
}

// SndPcmPlayer_Stop (0x020bf66c): stops the channel timer of an active player and clears the active flag.
void SndPcmPlayer_Stop(SndPcmPlayer *player) {
    if (player->playing == 0) {
        return;
    }
    SND_StopTimer(1 << player->channel, 0, 0, 0);
    player->playing = 0;
}

// SndPcmPlayer_SetVolume (0x020bf6a8): sets the volume of the channel of an active player.
void SndPcmPlayer_SetVolume(SndPcmPlayer *player, s32 volume) {
    if (player->playing == 0) {
        return;
    }
    SND_SetChannelVolume(1 << player->channel, volume, 0);
}

// SndPcmPlayer_SetPan (0x020bf6d0): sets the pan of the channel of an active player.
void SndPcmPlayer_SetPan(SndPcmPlayer *player, s32 pan) {
    if (player->playing == 0) {
        return;
    }
    SND_SetChannelPan(1 << player->channel, pan);
}

// SndPcmPlayer_IsPlaying (0x020bf6f4): returns 1 while the command of the player is pending, otherwise checks whether
// the channel still plays and clears the active flag when it stopped.
s32 SndPcmPlayer_IsPlaying(SndPcmPlayer *player) {
    if (player->playing == 0) {
        return 0;
    }
    if (player->finished == 0) {
        if (SND_IsFinishedCommandTag(player->tag) == 0) {
            return 1;
        }
        player->finished = 1;
    }
    if (SND_GetChannelStatus() & (1 << player->channel)) {
        return 1;
    }
    player->playing = 0;
    return 0;
}

// SndPcmPlayer_Wait (0x020bf750): waits for the command of an idle player (flushing its channel), or for the
// command and then for the channel to stop when the player is active.
void SndPcmPlayer_Wait(SndPcmPlayer *player) {
    u32 tag;

    if (player->playing == 0) {
        if ((SND_GetChannelStatus() & (1 << player->channel)) == 0) {
            return;
        }
        tag = SND_GetCurrentCommandTag();
        SND_FlushCommand(1);
        SND_WaitForCommandProc(tag);
        return;
    }
    if (player->finished == 0) {
        SND_WaitForCommandProc(player->tag);
        player->finished = 1;
    }
    while (SND_GetChannelStatus() & (1 << player->channel)) {
    }
}
