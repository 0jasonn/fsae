#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "engine/sound/sndvoice.h"

// Functions in this file (provisional names, role not confirmed):
//   NNS_SndHandleInit (NNS_SndHandleInit), NNS_SndHandleReleaseSeq (NNS_SndHandleReleaseSeq), NNS_SndPlayerCountPlayingSeqByPlayerNo (NNS_SndPlayerCountPlayingSeqByPlayerNo),
//   NNS_SndPlayerSetVolume (NNS_SndPlayerSetVolume), NNS_SndPlayerSetInitialVolume (NNS_SndPlayerSetInitialVolume)

// NNS_SndHandleInit (0x020bf954): clears the first word of the reference (no check).
extern "C" void NNS_SndHandleInit(void * volatile *ref);
void NNS_SndHandleInit(void * volatile *ref) {
    *ref = 0;
}

// NNS_SndHandleReleaseSeq (0x020bf960): when the reference holds an object, its first word is cleared and the reference too.
extern "C" void NNS_SndHandleReleaseSeq(void * volatile *ref);
void NNS_SndHandleReleaseSeq(void * volatile *ref) {
    if (*ref != 0) {
        ((SndVoice *)*ref)->ref = NULL;
        *ref = 0;
    }
}

// NNS_SndPlayerCountPlayingSeqByPlayerNo (0x020bf97c): number of voices that play on a sound player.
extern "C" u16 NNS_SndPlayerCountPlayingSeqByPlayerNo(s32 index);
u16 NNS_SndPlayerCountPlayingSeqByPlayerNo(s32 index) {
    return sndPlayerTable[index].voiceList.count;
}

// NNS_SndPlayerSetVolume (0x020bf994): sets the external volume of the voice in the reference, when there is one.
extern "C" void NNS_SndPlayerSetVolume(void * volatile *ref, u8 value);
void NNS_SndPlayerSetVolume(void * volatile *ref, u8 value) {
    if (*ref != 0) {
        ((SndVoice *)*ref)->externalVolume = value;
    }
}

// NNS_SndPlayerSetInitialVolume (0x020bf9a8): sets the initial volume of the voice in the reference, when there is one.
void NNS_SndPlayerSetInitialVolume(void * volatile *ref, u8 value) {
    if (*ref != 0) {
        ((SndVoice *)*ref)->initialVolume = value;
    }
}
