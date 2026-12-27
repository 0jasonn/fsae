#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"
#include "engine/sound/sndvoice.h"

// Functions in this file (provisional names, role not confirmed):
//   Menu_ClearRef (Menu_ClearRef), Menu_ReleaseRef (Menu_ReleaseRef), Menu_GetSlotWord (Menu_GetSlotWord),
//   Menu_SetRefByte41 (Menu_SetRefByte41), Menu_SetRefByte40 (Menu_SetRefByte40)

// Menu_ClearRef (0x020bf954): clears the first word of the reference (no check).
extern "C" void Menu_ClearRef(void * volatile *ref);
void Menu_ClearRef(void * volatile *ref) {
    *ref = 0;
}

// Menu_ReleaseRef (0x020bf960): when the reference holds an object, its first word is cleared and the reference too.
extern "C" void Menu_ReleaseRef(void * volatile *ref);
void Menu_ReleaseRef(void * volatile *ref) {
    if (*ref != 0) {
        ((SndVoice *)*ref)->ref = NULL;
        *ref = 0;
    }
}

// Menu_GetSlotWord (0x020bf97c): number of voices that play on a sound player.
extern "C" u16 Menu_GetSlotWord(s32 index);
u16 Menu_GetSlotWord(s32 index) {
    return sndPlayerTable[index].voiceList.count;
}

// Menu_SetRefByte41 (0x020bf994): sets the external volume of the voice in the reference, when there is one.
extern "C" void Menu_SetRefByte41(void * volatile *ref, u8 value);
void Menu_SetRefByte41(void * volatile *ref, u8 value) {
    if (*ref != 0) {
        ((SndVoice *)*ref)->externalVolume = value;
    }
}

// Menu_SetRefByte40 (0x020bf9a8): sets the initial volume of the voice in the reference, when there is one.
void Menu_SetRefByte40(void * volatile *ref, u8 value) {
    if (*ref != 0) {
        ((SndVoice *)*ref)->initialVolume = value;
    }
}
