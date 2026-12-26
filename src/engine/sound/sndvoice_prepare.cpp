#include "engine/sound/snd_seq.h"
#include "engine/menusound.h"
extern "C" void SndVoice_PrepareSeq(SndVoice *voice, const void *data, u32 offset, const void *bank) {
    SndVoiceFull *v = (SndVoiceFull *)voice;
    SndList *list = v->list;
    SND_PrepareSeq(v->track, data, offset, bank);
    u32 mask = *(u32 *)((u8 *)list + 0x1c);
    if (mask) SND_SetTrackAllocatableChannel(v->track, 0xffff, mask);
    SndVoice_Reset(voice);
    v->commandTag = SND_GetCurrentCommandTag();
    v->startPending = 1;
    v->state = 1;
}
