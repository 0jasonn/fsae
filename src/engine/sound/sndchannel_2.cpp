#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "sdk/snd/snd_command.h"
#include "sdk/snd/snd_work.h"
#include "engine/sndpcm.h"

// Functions in this file (provisional names; the PCM player holds the channel index at +0 and the state words):
//   SndPcmPlayer_Stop (SndPcmPlayer_Stop), SndPcmPlayer_SetVolume (SndPcmPlayer_SetVolume), SndPcmPlayer_SetPan (SndPcmPlayer_SetPan),
//   SndPcmPlayer_IsPlaying (SndPcmPlayer_IsPlaying), SndPcmPlayer_Wait (SndPcmPlayer_Wait)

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
