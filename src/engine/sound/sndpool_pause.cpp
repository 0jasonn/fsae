#include "engine/sound/sndlink.h"
#include "engine/sound/sndvoice.h"
extern "C" void SndVoicePool_SetPaused(s32 index, s32 arg) {
    u8 *node = NNS_FndGetNextListObject(&sndPlayerTable[index].voiceList, 0);
    if (!node) return;
    do {
        u8 *next = NNS_FndGetNextListObject(&sndPlayerTable[index].voiceList, node);
        SndVoice_SetPaused((SndVoice *)node, arg);
        node = next;
    } while (node);
}
