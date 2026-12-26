#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "engine/sound/sndslot.h"
#include "engine/sound/sndvoice.h"

// Functions in this file (provisional names; the sound slots are 0x44-byte records at sndVoiceTable, the lists are
// 0x24-byte heads at sndPlayerTable):
//   SndSlot_ReleaseFirst (SndSlot_ReleaseFirst), SndSlot_ReleaseAll (SndSlot_ReleaseAll), SndSlot_ResetFirst (SndSlot_ResetFirst)


extern "C" {
void SndVoice_Setup(void *obj, s32 arg);
void *LinkList_Next(void *head, void *node);
}

// SndSlot_ReleaseFirst (0x020bf89c): releases the object held in the first word of the slot.
void SndSlot_ReleaseFirst(void *slot, s32 arg) {
    SndVoice_Setup(*(void **)slot, arg);
}

// SndSlot_ReleaseAll (0x020bf8ac): releases every slot whose flag at +0x2c is set.
extern "C" void SndSlot_ReleaseAll(s32 arg);
void SndSlot_ReleaseAll(s32 arg) {
    s32 i;
    SndVoice *voice;

    for (i = 0; i < 16; i++) {
        voice = &sndVoiceTable[i];
        if (voice->state != 0) {
            SndVoice_Setup(voice, arg);
        }
    }
}

// SndSlot_ResetFirst (0x020bf8ec): resets the object held in the first word of the slot.
extern "C" void SndSlot_ResetFirst(void **slot, s32 arg);
void SndSlot_ResetFirst(void **slot, s32 arg) {
    SndVoice_SetPaused((SndVoice *)*slot, arg);
}
