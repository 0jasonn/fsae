#include "engine/functions.h"
#include "global.h"
#include "ui/widget/menu.h"

// Forwards to the sound volume setter.
void NNS_SndSetMasterVolume(s32 volume) {
    SND_SetMasterVolume(volume);
}
