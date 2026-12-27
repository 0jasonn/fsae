#include "engine/functions.h"
#include "engine/menusound.h"
#include "engine/sound/snd_seq.h"

void NNS_SndPlayerSetChannelPriority(void * volatile *ref, u8 priority) {
    if (*ref != NULL) {
        SND_SetPlayerChannelPriority(((SndVoice *)*ref)->track, priority);
    }
}

void NNS_SndPlayerSetTrackPan(void * volatile *ref, u32 trackMask, s32 pan) {
    if (*ref != NULL) {
        SND_SetTrackPan(((SndVoice *)*ref)->track, trackMask, pan);
    }
}
