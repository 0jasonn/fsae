#include "engine/sound/snd_seq.h"
extern "C" u8 data_02183ec4[];
struct SoundGroup {
    SndListLinks list0;
    SndListLinks list1;
    u32 active;
    u32 field1c;
    u8 field20;
};
extern "C" void func_020bfa68(void) {
    s32 i;
    SndVoiceFull *voice;
    SoundGroup *group;
    s32 j;
    SndList_Init(&data_02183eb8, 20);
    SndList_Init(&data_02183eac, 20);
    for (i = 0; i < 16; i++) {
        voice = (SndVoiceFull *)(data_02183ec4 + i * 0x44);
        voice->state = 0;
        voice->track = i;
        SndList_Append(&data_02183eac, (u8 *)voice);
    }
    for (j = 0; j < 32; j++) {
        group = (SoundGroup *)(data_02184304 + j * 0x24);
        SndList_Init(&group->list0, 12);
        SndList_Init(&group->list1, 0);
        group->field20 = 0x7f;
        group->active = 1;
        group->field1c = 0;
    }
}
