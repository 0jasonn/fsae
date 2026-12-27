#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "engine/sound/sndslot.h"
#include "engine/sound/sndvoice.h"

// Functions in this file (provisional names; the sound slots are 0x44-byte records at sndVoiceTable, the lists are
// 0x24-byte heads at sndPlayerTable):
//   NNS_SndPlayerStopSeq (NNS_SndPlayerStopSeq), NNS_SndPlayerStopSeqAll (NNS_SndPlayerStopSeqAll), NNS_SndPlayerPause (NNS_SndPlayerPause)


extern "C" {
void SndVoice_StopWithFade(void *obj, s32 arg);
void *NNS_FndGetNextListObject(void *head, void *node);
}

// NNS_SndPlayerStopSeq (0x020bf89c): releases the object held in the first word of the slot.
void NNS_SndPlayerStopSeq(void *slot, s32 arg) {
    SndVoice_StopWithFade(*(void **)slot, arg);
}

// NNS_SndPlayerStopSeqAll (0x020bf8ac): releases every slot whose flag at +0x2c is set.
extern "C" void NNS_SndPlayerStopSeqAll(s32 arg);
void NNS_SndPlayerStopSeqAll(s32 arg) {
    s32 i;
    SndVoice *voice;

    for (i = 0; i < 16; i++) {
        voice = &sndVoiceTable[i];
        if (voice->state != 0) {
            SndVoice_StopWithFade(voice, arg);
        }
    }
}

// NNS_SndPlayerPause (0x020bf8ec): resets the object held in the first word of the slot.
extern "C" void NNS_SndPlayerPause(void **slot, s32 arg);
void NNS_SndPlayerPause(void **slot, s32 arg) {
    SndVoice_SetPaused((SndVoice *)*slot, arg);
}
