#include "engine/sound/snd_seq.h"
extern "C" void SndVoice_InitAll(void) {
    s32 i;
    SndVoice *voice;
    SndPlayer *player;
    s32 j;
    NNS_FndInitList(&sndVoiceActiveList, 20);
    NNS_FndInitList(&sndVoiceFreeList, 20);
    for (i = 0; i < 16; i++) {
        voice = &sndVoiceTable[i];
        voice->state = 0;
        voice->track = i;
        NNS_FndAppendListObject(&sndVoiceFreeList, (u8 *)voice);
    }
    for (j = 0; j < 32; j++) {
        player = &sndPlayerTable[j];
        NNS_FndInitList(&player->voiceList, 12);
        NNS_FndInitList(&player->heapList, 0);
        player->volume = 0x7f;
        player->playableSeqCount = 1;
        player->channelMask = 0;
    }
}
