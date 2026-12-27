#include "engine/functions.h"
#include "global.h"
#include "engine/sound/snd_seq.h"

// NNS_SndPlayerSetTempoRatio: sets the tempo ratio of the track of the voice the reference holds, when there is one.
extern "C" void NNS_SndPlayerSetTempoRatio(SndVoiceRef *ref, s32 tempo);
void NNS_SndPlayerSetTempoRatio(SndVoiceRef *ref, s32 tempo) {
    if (ref->voice != 0) {
        SND_SetPlayerTempoRatio(ref->voice->track, tempo);
    }
}
