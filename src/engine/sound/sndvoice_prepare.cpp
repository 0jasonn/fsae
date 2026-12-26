#include "engine/sound/snd_seq.h"
#include "engine/menusound.h"
extern "C" void SndVoice_PrepareSeq(SndVoice *voice, const void *data, u32 offset, const void *bank) {
    SndPlayer *player = voice->player;
    SND_PrepareSeq(voice->track, data, offset, bank);
    u32 mask = player->channelMask;
    if (mask) SND_SetTrackAllocatableChannel(voice->track, 0xffff, mask);
    SndVoice_Reset(voice);
    voice->commandTag = SND_GetCurrentCommandTag();
    voice->startPending = 1;
    voice->state = 1;
}
