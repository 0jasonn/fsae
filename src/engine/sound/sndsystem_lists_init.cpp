#include "engine/sound/snd_seq.h"
struct SoundGroup {
    SndListLinks list0;
    SndListLinks list1;
    u32 active;
    u32 channelMask;
    u8 volume;
};
extern "C" void SndVoice_InitAll(void) {
    s32 i;
    SndVoiceFull *voice;
    SoundGroup *group;
    s32 j;
    SndList_Init(&sndVoiceActiveList, 20);
    SndList_Init(&sndVoiceFreeList, 20);
    for (i = 0; i < 16; i++) {
        voice = (SndVoiceFull *)(sndVoiceTable + i * 0x44);
        voice->state = 0;
        voice->track = i;
        SndList_Append(&sndVoiceFreeList, (u8 *)voice);
    }
    for (j = 0; j < 32; j++) {
        group = (SoundGroup *)(sndPlayerTable + j * 0x24);
        SndList_Init(&group->list0, 12);
        SndList_Init(&group->list1, 0);
        group->volume = 0x7f;
        group->active = 1;
        group->channelMask = 0;
    }
}
