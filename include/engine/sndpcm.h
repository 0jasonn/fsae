#ifndef ENGINE_SNDPCM_H
#define ENGINE_SNDPCM_H

#include "engine/functions.h"
#include "sdk/snd/snd_command.h"  // TwlSDK SND command API (and OS_InitMutex)

// PCM player (0x14 bytes, one per hardware channel in sndPcmPlayerTable): hardware channel, sample rate, playing flag and the command tag of the start request.
typedef struct SndPcmPlayer {
    /* 00 */ s32 channel;
    /* 04 */ s32 rate;
    /* 08 */ s32 playing;
    /* 0c */ s32 finished;
    /* 10 */ u32 tag;
} SndPcmPlayer;

extern "C" {
s32 SndPcmPlayer_Start(SndPcmPlayer *self, s32 format, const void *data, s32 repeat, s32 loopStart, s32 length,
                       s32 rate, s32 volume, s32 divisor, s32 pan);
void SndPcmPlayer_Stop(SndPcmPlayer *player);                 // 0x020bf66c
void SndPcmPlayer_SetVolume(SndPcmPlayer *player, s32 volume); // 0x020bf6a8
void SndPcmPlayer_SetPan(SndPcmPlayer *player, s32 pan);       // 0x020bf6d0
s32 SndPcmPlayer_IsPlaying(SndPcmPlayer *player);              // 0x020bf6f4
void SndPcmPlayer_Wait(SndPcmPlayer *player);                  // 0x020bf750
SndPcmPlayer *SndChannel_Reserve(u32 index);                   // 0x020bf4e4
void SndChannel_UnlockIndex(SndPcmPlayer *player);             // 0x020bf528
extern SndPcmPlayer sndPcmPlayerTable[];
u32 SND_GetCurrentCommandTag(void);
}

#endif
