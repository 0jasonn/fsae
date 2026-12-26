#include "engine/sound/snd_seq.h"
extern "C" void SndVoice_InitAll(void) {
    s32 i;
    SndVoice *voice;
    SndPlayer *player;
    s32 j;
    SndList_Init(&sndVoiceActiveList, 20);
    SndList_Init(&sndVoiceFreeList, 20);
    for (i = 0; i < 16; i++) {
        voice = &sndVoiceTable[i];
        voice->state = 0;
        voice->track = i;
        SndList_Append(&sndVoiceFreeList, (u8 *)voice);
    }
    for (j = 0; j < 32; j++) {
        player = &sndPlayerTable[j];
        SndList_Init(&player->voiceList, 12);
        SndList_Init(&player->heapList, 0);
        player->volume = 0x7f;
        player->playableSeqCount = 1;
        player->channelMask = 0;
    }
}
