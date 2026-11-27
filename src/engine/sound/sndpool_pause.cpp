#include "engine/sound/sndlink.h"
#include "engine/sound/sndvoice.h"
extern "C" void SndVoice_SetPaused(SndVoice *, s32);
extern "C" void func_020bf8fc(s32 index, s32 arg) {
    u8 *node = LinkList_Next((SndList *)(data_02184304 + index * 0x24), 0);
    if (!node) return;
    do {
        u8 *next = LinkList_Next((SndList *)(data_02184304 + index * 0x24), node);
        SndVoice_SetPaused((SndVoice *)node, arg);
        node = next;
    } while (node);
}
